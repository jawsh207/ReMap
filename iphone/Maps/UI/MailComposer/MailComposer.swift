@objcMembers
final class MailComposer: NSObject {

  private static let mailComposer = MailComposer()
  private static var topViewController: UIViewController { .topViewController() }

  private override init() {}

  /// Composes an email with the provided subject, body and attachment file for the given recipients.
  static func sendEmail(subject: String? = nil, body: String? = nil, toRecipients recipients: [String], attachmentFileURL: URL? = nil) {
    sendEmailWith(subject: subject ?? "",
                  body: body ?? "" ,
                  toRecipients: recipients,
                  attachmentFileURL: attachmentFileURL)
  }

  /// Opens a new issue on the tracker, because the project has no support mailbox. The title and a
  /// short description of the device are filled in; nothing is sent until the user submits the page.
  static func sendBugReportWith(title: String) {
    let appInfo = AppInfo.shared()
    let device = String(format: "App: %@ (%@)\niOS: %@\nDevice: %@\nLanguage: %@",
                        appInfo.bundleVersion, appInfo.buildNumber,
                        UIDevice.current.systemVersion, appInfo.deviceModel,
                        Locale.preferredLanguages.first ?? "")
    let body = "**What happened?**\n\n\n**Device**\n```\n\(device)\n```\n"
    guard var components = URLComponents(string: String(localized: "translated_om_site_url") + "/issues/new") else {
      return
    }
    components.queryItems = [URLQueryItem(name: "title", value: title), URLQueryItem(name: "body", value: body)]
    if let url = components.url {
      UIApplication.shared.open(url)
    }
  }

  private static func sendEmailWith(subject: String, body: String, toRecipients recipients: [String], attachmentFileURL: URL? = nil) {
    // If the attachment file path is provided, the default mail composer should be used, if possible.
    if let attachmentFileURL, MWMMailViewController.canSendMail(), let attachmentData = try? Data(contentsOf: attachmentFileURL) {
      let mailViewController = MWMMailViewController()
      mailViewController.mailComposeDelegate = mailComposer
      mailViewController.setSubject(subject)
      mailViewController.setMessageBody(body, isHTML:false)
      mailViewController.setToRecipients(recipients)
      mailViewController.addAttachmentData(attachmentData, mimeType: "application/zip", fileName: attachmentFileURL.lastPathComponent)
      topViewController.present(mailViewController, animated: true, completion:nil)
    } else if !openDefaultMailApp(subject: subject, body: body, recipients: recipients) {
      showMailComposingAlert(recipients: recipients)
    }
  }

  private static func openDefaultMailApp(subject: String, body: String, recipients: [String]) -> Bool {
    var components = URLComponents(string: "mailto:\(recipients.joined(separator: ";"))")
    components?.queryItems = [
      URLQueryItem(name: "subject", value: subject),
      URLQueryItem(name: "body", value: body.replacingOccurrences(of: "\n", with: "\r\n")),
    ]

    if let url = components?.url, UIApplication.shared.canOpenURL(url) {
      UIApplication.shared.open(url)
      return true
    }
    return false
  }

  private static func showMailComposingAlert(recipients: [String]) {
    let text = String(format:L("email_error_body"), recipients.joined(separator: ";"))
    let alert = UIAlertController(title: L("email_error_title"), message: text, preferredStyle: .alert)
    let action = UIAlertAction(title: L("ok"), style: .default, handler: nil)
    alert.addAction(action)
    topViewController.present(alert, animated: true, completion: nil)
  }

}

// MARK: - MFMailComposeViewControllerDelegate
extension MailComposer: MFMailComposeViewControllerDelegate {
  func mailComposeController(_ controller: MFMailComposeViewController, didFinishWith result: MFMailComposeResult, error: Error?) {
    controller.dismiss(animated: true, completion: nil)
  }
}
