use serde::{Deserialize, Serialize};
use std::fs;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AppSettings {
    pub db_settings: DbParams,
    pub spider_settings: SpiderParams,
    pub origins: Vec<OriginSettings>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct DbParams {
    pub uri: String,
    pub db_name: String,
    pub storage_collection: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SpiderParams {
    pub client_agent: String,
    pub request_delay: u64,
    pub connection_timeout: u64,
    pub parallel_tasks: usize,
    pub depth_limit: u32,
    pub doc_limit: usize, 
    pub refresh_interval: u64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct OriginSettings {
    pub name: String,
    pub initial_urls: Vec<String>,
    pub enable_sitemap: bool,
}

impl AppSettings {
    pub fn load_from_path(path: &str) -> Result<Self, Box<dyn std::error::Error>> {
        let file_content = fs::read_to_string(path)?;
        let settings: AppSettings = serde_yaml::from_str(&file_content)?;
        Ok(settings)
    }
}
