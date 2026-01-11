use crate::config::DbParams;
use crate::document::WebPage;
use mongodb::{Client, Collection, options::ClientOptions};
use mongodb::bson::doc;
use log::{info, warn};

pub struct DataStorage {
    storage: Collection<WebPage>,
}

impl DataStorage {
    pub async fn initialize(params: &DbParams) -> Result<Self, Box<dyn std::error::Error>> {
        let connection_opts = ClientOptions::parse(&params.uri).await?;
        let mongo_client = Client::with_options(connection_opts)?;
        
        let database = mongo_client.database(&params.db_name);
        let storage = database.collection::<WebPage>(&params.storage_collection);
        
        Ok(Self { storage })
    }
    
    pub async fn store_record(&self, page: &WebPage) -> Result<(), Box<dyn std::error::Error>> {
        let query_filter = doc! { "canonical_url": &page.canonical_url };
        
        let found_record = self.storage.find_one(query_filter.clone(), None).await?;
        
        if let Some(stored_record) = found_record {
            if stored_record.page_checksum != page.page_checksum {
                self.storage.replace_one(query_filter, page, None).await?;
                info!("Updated: {}", page.url);
            }
        } else {
            self.storage.insert_one(page, None).await?;
            info!("Inserted: {}", page.url);
        }
        
        Ok(())
    }
    
    pub async fn dump_to_json(&self, output_path: &str) -> Result<usize, Box<dyn std::error::Error>> {
        use futures::stream::StreamExt;
        use std::fs::File;
        use std::io::{Write, BufWriter};
        use std::time::Instant;
        
        info!("Exporting to: {}", output_path);
        let start_time = Instant::now();
        
        let total_count = self.storage.count_documents(None, None).await?;
        info!("Total: {}", total_count);
        
        let output_file = File::create(output_path)?;
        let mut buffered_writer = BufWriter::with_capacity(1024 * 1024, output_file);
        
        let mut result_iter = self.storage.find(None, None).await?;
        let mut processed = 0;
        
        while let Some(result) = result_iter.next().await {
            match result {
                Ok(page) => {
                    let json_line = serde_json::to_string(&page)?;
                    writeln!(buffered_writer, "{}", json_line)?;
                    processed += 1;
                    
                    if processed % 100 == 0 {
                        buffered_writer.flush()?;
                        info!("Exported {}/{}", processed, total_count);
                    }
                },
                Err(e) => warn!("Error: {}", e),
            }
        }
        
        buffered_writer.flush()?;
        info!("Done: {} in {:.2}s", processed, start_time.elapsed().as_secs_f64());
        
        Ok(processed)
    }
}
