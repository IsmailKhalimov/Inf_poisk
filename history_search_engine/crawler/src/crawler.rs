use crate::config::AppSettings;
use crate::database::DataStorage;
use crate::document::WebPage;
use crate::html_parser::MarkupExtractor;
use log::{info, warn, error};
use reqwest::Client;
use std::collections::HashSet;
use std::sync::Arc;
use std::sync::atomic::{AtomicUsize, Ordering};
use tokio::sync::RwLock;
use tokio::time::{sleep, Duration};
use futures::stream::{self, StreamExt};

pub struct WebSpider {
    settings: AppSettings,
    storage: DataStorage,
    http_client: Client,
    processed_urls: Arc<RwLock<HashSet<String>>>,
    fetched_counter: Arc<AtomicUsize>,
}

#[derive(Clone)]
struct FetchTask {
    address: String,
    level: u32,
    origin: String,
}

impl WebSpider {
    pub fn create(settings: AppSettings, storage: DataStorage) -> Self {
        let http_client = Client::builder()
            .user_agent(&settings.spider_settings.client_agent)
            .timeout(Duration::from_secs(settings.spider_settings.connection_timeout))
            .build()
            .expect("Failed to build HTTP client");

        Self {
            settings,
            storage,
            http_client,
            processed_urls: Arc::new(RwLock::new(HashSet::new())),
            fetched_counter: Arc::new(AtomicUsize::new(0)),
        }
    }

    pub async fn run(self: Arc<Self>) -> Result<(), Box<dyn std::error::Error>> {
        let mut task_queue = Vec::new();

        for origin in &self.settings.origins {
            for initial_url in &origin.initial_urls {
                task_queue.push(FetchTask {
                    address: initial_url.clone(),
                    level: 0,
                    origin: origin.name.clone(),
                });
            }
        }

        info!("Starting: {} URLs, limit {}", task_queue.len(), self.settings.spider_settings.doc_limit);

        for current_depth in 0..=self.settings.spider_settings.depth_limit {
            let current_total = self.fetched_counter.load(Ordering::Relaxed);
            if current_total >= self.settings.spider_settings.doc_limit {
                info!("Limit reached: {}", current_total);
                break;
            }

            let active_layer: Vec<_> = task_queue.iter()
                .filter(|task| task.level == current_depth)
                .cloned()
                .collect();

            if active_layer.is_empty() {
                break;
            }

            info!("Depth {}: {} URLs ({}/{})", current_depth, active_layer.len(), current_total, self.settings.spider_settings.doc_limit);

            let fetch_results: Vec<(Vec<String>, bool)> = stream::iter(active_layer)
                .map(|task| {
                    let spider_ref = self.clone();
                    async move { spider_ref.fetch_page_limited(task).await }
                })
                .buffer_unordered(self.settings.spider_settings.parallel_tasks)
                .collect()
                .await;

            let current_total = self.fetched_counter.load(Ordering::Relaxed);
            if current_total >= self.settings.spider_settings.doc_limit {
                info!("Limit: {}", current_total);
                break;
            }

            for (discovered_links, success_flag) in fetch_results {
                if success_flag {
                    for link_url in discovered_links.into_iter().take(30) {
                        if self.is_valid_target(&link_url) {
                            task_queue.push(FetchTask {
                                address: link_url,
                                level: current_depth + 1,
                                origin: "Wikipedia".to_string(),
                            });
                        }
                    }
                }
            }
        }

        let final_total = self.fetched_counter.load(Ordering::Relaxed);
        info!("Completed: {}", final_total);
        Ok(())
    }

    async fn fetch_page_limited(&self, task: FetchTask) -> (Vec<String>, bool) {
        let current_total = self.fetched_counter.load(Ordering::Relaxed);
        if current_total >= self.settings.spider_settings.doc_limit {
            return (Vec::new(), false);
        }

        let canonical = WebPage::make_canonical(&task.address);

        {
            let mut visited_set = self.processed_urls.write().await;
            if visited_set.contains(&canonical) {
                return (Vec::new(), false);
            }
            visited_set.insert(canonical.clone());
        }

        if self.settings.spider_settings.request_delay > 0 {
            sleep(Duration::from_millis(self.settings.spider_settings.request_delay)).await;
        }

        let http_response = match self.http_client.get(&task.address).send().await {
            Ok(resp) => resp,
            Err(e) => {
                warn!("Fetch failed {}: {}", task.address, e);
                return (Vec::new(), false);
            }
        };

        if !http_response.status().is_success() {
            return (Vec::new(), false);
        }

        let markup_content = match http_response.text().await {
            Ok(text) => text,
            Err(e) => {
                warn!("Read failed {}: {}", task.address, e);
                return (Vec::new(), false);
            }
        };

        let web_page = WebPage::create(task.address.clone(), markup_content.clone(), task.origin.clone());
        
        if let Err(e) = self.storage.store_record(&web_page).await {
            error!("Save failed {}: {}", task.address, e);
            return (Vec::new(), false);
        }

        let total = self.fetched_counter.fetch_add(1, Ordering::Relaxed) + 1;
        
        if total % 500 == 0 {
            info!("Progress: {}/{}", total, self.settings.spider_settings.doc_limit);
        }

        let discovered_links = MarkupExtractor::gather_hyperlinks(&markup_content, &task.address);
        (discovered_links, true)
    }

    fn is_valid_target(&self, address: &str) -> bool {
        address.starts_with("http") &&
        (address.contains("wikipedia.org/wiki") || address.contains("histrf.ru")) &&
        !address.contains("Special:") &&
        !address.contains("File:") &&
        !address.contains("Category:") &&
        !address.contains("Template:") &&
        !address.contains("Help:") &&
        !address.contains("Talk:")
    }
}
