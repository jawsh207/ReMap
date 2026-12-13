#!/usr/bin/env python3
"""One-off cleanup: remove every CoMaps support address and send reports to GitHub."""
import glob, io, re

NOREPLY = '76641448+jawsh207@users.noreply.github.com'

SOCIAL_MEDIA = '''import SwiftUI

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
'''


def rd(p):
    return io.open(p, encoding='utf-8').read()


def wr(p, s):
    io.open(p, 'w', encoding='utf-8', newline='').write(s)


def sub(p, a, b):
    s = rd(p)
    assert a in s, (p, a[:60])
    wr(p, s.replace(a, b, 1))


def cut(p, a, b, keep=''):
    s = rd(p)
    i = s.index(a)
    j = s.index(b, i)
    wr(p, s[:i] + keep + s[j:])


def drop(p, ids):
    lines = rd(p).split('\n')
    for item in ids:
        hits = [n for n, line in enumerate(lines) if 'android:id=\"@+id/%s\"' % item in line]
        assert hits, (p, item)
        for n in reversed(hits):
            a = n
            while a > 0 and not lines[a].lstrip().startswith('<'):
                a -= 1
            b = n
            while not lines[b].rstrip().endswith('/>'):
                b += 1
            del lines[a:b + 1]
    wr(p, '\n'.join(lines))


# 1. The mangled mailto links in the FAQ page go to the issue tracker.
p = 'data/faq.html'
s = rd(p)
s = s.replace('href=\"mailto:support@github.com/jawsh207/ReMap\"',
              'href=\"https://github.com/jawsh207/ReMap/issues\"')
wr(p, s)

# 2. Android: no support mailbox, reports go to the issue tracker.
p = 'android/app/build.gradle.kts'
s = rd(p)
s = re.sub(r'^ *buildConfigField\(\"String\", \"SUPPORT_MAIL\", .*$\n', '', s, flags=re.M)
assert 'SUPPORT_MAIL' not in s
wr(p, s)

p = 'android/app/src/main/java/app/organicmaps/util/Utils.java'
cut(p, '  public static void sendBugReport(', '  public static void navigateToParent(', '''  public static void sendBugReport(@NonNull ActivityResultLauncher<SharingUtils.SharingIntent> launcher,
                                   @NonNull Activity activity, @NonNull String subject, @NonNull String body)
  {
    openUrl(activity, activity.getString(R.string.app_site_url) + "/issues/new");
  }

  public static void sendCrashReport(@NonNull ActivityResultLauncher<SharingUtils.SharingIntent> launcher,
                                     @NonNull Activity activity, @NonNull String subject, @NonNull String body,
                                     @NonNull List<String> extraFiles)
  {
    openUrl(activity, activity.getString(R.string.app_site_url) + "/issues/new");
  }

  public static void sendFeedback(@NonNull ActivityResultLauncher<SharingUtils.SharingIntent> launcher,
                                  @NonNull Activity activity)
  {
    openUrl(activity, activity.getString(R.string.app_site_url) + "/issues/new");
  }

''')

p = 'android/app/src/main/java/app/organicmaps/help/HelpFragment.java'
s = rd(p)
s = s.replace('    setupItem(R.id.email, true, root);\n', '')
s = s.replace('    else if (id == R.id.email)\n'
              '      Utils.sendTo(requireContext(), BuildConfig.SUPPORT_MAIL, getString(R.string.project_name));\n', '')
wr(p, s)

for p in ['android/app/src/main/res/layout/about.xml', 'android/app/src/main/res/layout-land/about.xml']:
    drop(p, ['email'])

sub('android/app/src/main/res/layout/place_page_email.xml',
    'tools:text=\"support@comaps.app\"', 'tools:text=\"you@example.com\"')

for p in ['android/app/src/google/play/contact-email.txt', 'android/app/src/fdroid/play/contact-email.txt']:
    wr(p, NOREPLY + '\n')

# 3. iOS: no support mailbox, reports go to the issue tracker.
wr('iphone/Maps/Model/Social Media.swift', SOCIAL_MEDIA)

p = 'iphone/Maps/UI/MailComposer/MailComposer.swift'
cut(p, '  /// Composes an email with the additional app information',
    '  private static func sendEmailWith(', '''  /// Opens the issue tracker, because the project has no support mailbox.
  static func sendBugReportWith(title: String) {
    if let url = URL(string: String(localized: "translated_om_site_url") + "/issues/new") {
      UIApplication.shared.open(url)
    }
  }

''')

sub('xcode/fastlane/Fastfile', "      beta_app_feedback_email: 'testflight@comaps.app',\n", '')

# 4. Project files that still named a CoMaps address.
for p in glob.glob('tools/python/*/setup.py') + ['libs/pyhelpers/setup.py', 'tools/python/data/base.py']:
    s = rd(p)
    if 'author_email' in s:
        s = re.sub(r'author_email=([\"\'])[^\"\']*@comaps\.app\1', 'author_email=\"%s\"' % NOREPLY, s)
        wr(p, s)

sub('tools/python/generate_taginfo.py', '"contact_email": "hello@comaps.app"', '"contact_email": "%s"' % NOREPLY)

p = 'funding.json'
s = rd(p)
s = s.replace('"email": "hello@comaps.app"', '"email": "%s"' % NOREPLY)
wr(p, s)

p = 'SECURITY.md'
s = rd(p)
s = s.replace('You can report a security vulnerability by creating an issue or send mail to security@comaps.app',
              'You can report a security vulnerability by creating an issue')
wr(p, s)

p = 'docs/CPP_STYLE.md'
s = rd(p)
s = s.replace('- Use dev@comaps.app mailing list to ask all developers and bugs@comaps.app mailing list to post bugs\n', '')
wr(p, s)
