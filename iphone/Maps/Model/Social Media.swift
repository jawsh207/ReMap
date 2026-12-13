import SwiftUI

enum SocialMedia: CaseIterable, Identifiable {
    case github
    case email
    
    
    
    // MARK: Properties
    
    /// The e-mail address
    static let emailAddress: String = "ios@comaps.app"
    
    
    /// The id
    var id: Self { self }
    
    
    /// The description text
    var description: String {
        switch self {
            case .github:
                return String(localized: "social_codeberg")
            case .email:
                return String(localized: "social_email")
        }
    }
    
    
    /// The url
    var url: URL {
        switch self {
            case .github:
                return URL(string: "https://github.com/jawsh207/ReMap")!
            case .email:
                return URL(string: "mailto:\(SocialMedia.emailAddress)")!
        }
    }
    
    
    /// The image text
    var image: Image {
        switch self {
            case .github:
                return Image(systemName: "chevron.left.forwardslash.chevron.right")
            case .email:
                return Image(systemName: "envelope.fill")
        }
    }
}
