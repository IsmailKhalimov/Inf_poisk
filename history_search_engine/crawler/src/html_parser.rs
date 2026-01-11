use scraper::{Html, Selector};
use url::Url;

pub struct MarkupExtractor;

impl MarkupExtractor {
    pub fn gather_hyperlinks(markup: &str, base_address: &str) -> Vec<String> {
        let parsed_doc = Html::parse_document(markup);
        let link_selector = Selector::parse("a[href]").unwrap();
        let base_parsed = Url::parse(base_address).ok();
        
        let mut hyperlinks = Vec::new();
        
        for node in parsed_doc.select(&link_selector) {
            if let Some(href_attr) = node.value().attr("href") {
                if let Some(ref base_ref) = base_parsed {
                    if let Ok(absolute_url) = base_ref.join(href_attr) {
                        let url_string = absolute_url.to_string();
                        if Self::check_url_validity(&url_string) {
                            hyperlinks.push(url_string);
                        }
                    }
                }
            }
        }
        
        hyperlinks
    }
    
    fn check_url_validity(address: &str) -> bool {
        !address.starts_with("javascript:") &&
        !address.starts_with("mailto:") &&
        !address.starts_with("tel:") &&
        !address.starts_with("#")
    }
    
    pub fn has_historical_topic(address: &str, markup: &str) -> bool {
        let lower_address = address.to_lowercase();
        let lower_markup = markup.to_lowercase();
        
        let topic_markers = vec![
            "истор", "войн", "царь", "импер", "револю", 
            "ancient", "medieval", "dynasty", "battle", "empire"
        ];
        
        for marker in topic_markers {
            if lower_address.contains(marker) || lower_markup.contains(marker) {
                return true;
            }
        }
        
        false
    }
}
