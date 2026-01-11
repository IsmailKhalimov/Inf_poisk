mod config;
mod crawler;
mod database;
mod document;
mod html_parser;

use log::info;
use std::sync::Arc;
use std::process::Command;

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error>> {
    env_logger::init();
    
    let settings = config::AppSettings::load_from_path("config.yaml")?;
    info!("Configuration loaded successfully");
    
    let storage = database::DataStorage::initialize(&settings.db_settings).await?;
    info!("Connected to MongoDB");
    
    let spider = Arc::new(crawler::WebSpider::create(settings.clone(), storage));
    
    info!("Starting crawler with {} workers", settings.spider_settings.parallel_tasks);
    spider.clone().run().await?;
    
    info!("Crawling completed. Exporting to JSON using mongoexport...");
    
    // Используем системную команду mongoexport (быстрее!)
    let cmd_result = Command::new("mongoexport")
        .arg("--uri")
        .arg(&settings.db_settings.uri)
        .arg("--db")
        .arg(&settings.db_settings.db_name)
        .arg("--collection")
        .arg(&settings.db_settings.storage_collection)
        .arg("--out")
        .arg("/app/data/documents.json")
        .arg("--jsonArray")
        .output();
    
    match cmd_result {
        Ok(exec_status) => {
            if exec_status.status.success() {
                let output_text = String::from_utf8_lossy(&exec_status.stdout);
                info!("Export successful: {}", output_text);
            } else {
                let error_text = String::from_utf8_lossy(&exec_status.stderr);
                info!("mongoexport not available, using fallback method...");
                
                // Fallback: используем старый метод
                let export_storage = database::DataStorage::initialize(&settings.db_settings).await?;
                let exported = export_storage.dump_to_json("/app/data/documents.json").await?;
                info!("Exported {} documents using Rust method", exported);
            }
        },
        Err(_) => {
            info!("mongoexport command failed, using Rust export...");
            let export_storage = database::DataStorage::initialize(&settings.db_settings).await?;
            let exported = export_storage.dump_to_json("/app/data/documents.json").await?;
            info!("Exported {} documents", exported);
        }
    }
    
    Ok(())
}
