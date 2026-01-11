use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct WebPage {
    pub url: String,
    pub canonical_url: String,
    pub page_source: String,
    pub source: String,
    pub fetch_timestamp: i64,
    pub page_checksum: String,
}

impl WebPage {
    pub fn create(url: String, markup: String, origin: String) -> Self {
        let canonical = Self::make_canonical(&url);
        let checksum = Self::calculate_checksum(&markup);
        
        Self {
            url,
            canonical_url: canonical,
            page_source: markup,
            source: origin,
            fetch_timestamp: chrono::Utc::now().timestamp(),
            page_checksum: checksum,
        }
    }
    
    pub fn make_canonical(url_str: &str) -> String {
        if let Ok(mut parsed_url) = url::Url::parse(url_str) {
            parsed_url.set_fragment(None);
            
            let query_pairs: Vec<_> = parsed_url.query_pairs()
                .filter(|(key, _)| !key.starts_with("utm_") && key != "fbclid" && key != "gclid")
                .collect();
            
            if query_pairs.is_empty() {
                parsed_url.set_query(None);
            } else {
                let query_string: Vec<String> = query_pairs.iter()
                    .map(|(key, val)| format!("{}={}", key, val))
                    .collect();
                parsed_url.set_query(Some(&query_string.join("&")));
            }
            
            parsed_url.to_string().to_lowercase()
        } else {
            url_str.trim().to_lowercase()
        }
    }
    
    fn calculate_checksum(content: &str) -> String {
        let mut hash_engine = Sha256::new();
        hash_engine.update(content.as_bytes());
        format!("{:x}", hash_engine.finalize())
    }
}
