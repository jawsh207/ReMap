import SwiftUI

enum SocialMedia: CaseIterable, Identifiable {
    case github
    
    
    
    // MARK: Properties
    
    /// The id
    var id: Self { self }
    
    
    /// The description text
    var description: String {
        String(localized: "social_codeberg")
    }
    
    
    /// The url
    var url: URL {
        URL(string: "https://github.com/jawsh207/ReMap")!
    }
    
    
    /// The image text
    var image: Image {
        Image(systemName: "chevron.left.forwardslash.chevron.right")
    }
}
