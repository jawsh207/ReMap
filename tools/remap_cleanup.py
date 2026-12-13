#!/usr/bin/env python3
"""One-off cleanup: drop CoMaps-only links and point every link at the ReMap repo."""
import glob, io, re

REPO = 'https://github.com/jawsh207/ReMap'
URL = re.compile(r'https?://(?:www\.)?comaps\.app(?:/[^\s"\'<>\\)]*)?')

SOCIAL_MEDIA = '''import SwiftUI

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
                return URL(string: "mailto:\\(SocialMedia.emailAddress)")!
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
'''


def rd(p):
    return io.open(p, encoding='utf-8').read()


def wr(p, s):
    io.open(p, 'w', encoding='utf-8', newline='').write(s)


def sub(p, a, b):
    s = rd(p)
    assert a in s, (p, a[:50])
    wr(p, s.replace(a, b, 1))


def cut(p, a, b, keep=''):
    s = rd(p)
    i = s.index(a)
    j = s.index(b, i)
    wr(p, s[:i] + keep + s[j:])


def drop(p, ids):
    """Delete the XML element holding android:id=\"@+id/<id>\"."""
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


# 1. Links in the Android and iOS string resources.
files = sorted(glob.glob('android/app/src/main/res/values*/strings.xml'))
files += sorted(glob.glob('iphone/Maps/LocalizedStrings/*/Localizable.strings'))
for p in files:
    s = rd(p)
    t = URL.sub(REPO, s).replace('support@comaps.app', REPO + '/issues')
    t = re.sub(r'^.*(?:name=\"instagram_url\"|\"instagram_url\").*\n', '', t, flags=re.M)
    if t != s:
        wr(p, t)

# 2. In-app pages.
sub('data/welcome.html',
    '    <p>And of course, you always can check project updates on GitHub: <a href=\"https://github.com/jawsh207/ReMap\">https://github.com/jawsh207/ReMap</a></p>\n'
    '    <p>Or you can check our website: <a href=\"https://github.com/jawsh207/ReMap\">https://github.com/jawsh207/ReMap</a></p>\n',
    '    <p>You can check project updates on GitHub: <a href=\"https://github.com/jawsh207/ReMap\">https://github.com/jawsh207/ReMap</a></p>\n'
    '    <p>To report a problem or ask a question, open an issue: <a href=\"https://github.com/jawsh207/ReMap/issues\">https://github.com/jawsh207/ReMap/issues</a></p>\n')
sub('data/faq.html', 'please visit our web-site ',
    'please visit the project page on GitHub: ')

tag = rd('data/taginfo.json')
RAW = 'https://github.com/jawsh207/ReMap/raw/refs/heads/remap-links/'
for a, b in [
    ('https://codeberg.org/comaps/comaps/media/branch/main/docs/badges/logo.svg',
     RAW + 'docs/badges/logo.svg'),
    ('https://codeberg.org/comaps/comaps/raw/branch/main/', RAW),
    ('https://codeberg.org/comaps/comaps/', 'https://github.com/jawsh207/ReMap/'),
    ('https://comaps.app', 'https://github.com/jawsh207/ReMap'),
    ('\"name\": \"CoMaps\"', '\"name\": \"ReMap\"'),
    ('\"description\": \"CoMaps is', '\"description\": \"ReMap is'),
    ('\"contact_name\": \"CoMaps\"', '\"contact_name\": \"ReMap\"'),
    ('hello@comaps.app', '76641448+jawsh207@users.noreply.github.com'),
]:
    if a in tag:
        tag = tag.replace(a, b)
wr('data/taginfo.json', tag)

# 3. Android resources.
sub('android/app/src/main/res/values/donottranslate.xml',
    '  <string name=\"bluesky\" translatable=\"false\">Bluesky</string>',
    '  <string name=\"github\" translatable=\"false\">GitHub</string>\n'
    '  <string name=\"bluesky\" translatable=\"false\">Bluesky</string>')
for p in ['android/app/src/main/res/layout/about.xml', 'android/app/src/main/res/layout-land/about.xml']:
    drop(p, ['news', 'support_us', 'donate', 'code_repo', 'mastodon', 'matrix',
             'lemmy', 'bluesky', 'pixelfed', 'term_of_use_link'])
sub('android/app/src/main/res/layout/about.xml',
    'android:id=\"@+id/web\"\n        style=\"@style/MwmWidget.TextView.Item\"\n        android:text=\"@string/website\"',
    'android:id=\"@+id/web\"\n        style=\"@style/MwmWidget.TextView.Item\"\n        android:text=\"@string/github\"')
sub('android/app/src/main/res/layout-land/about.xml',
    'android:id=\"@+id/web\"\n        android:textAlignment=\"viewStart\"\n        style=\"@style/MwmWidget.TextView.Item\"\n        android:text=\"@string/website\"',
    'android:id=\"@+id/web\"\n        android:textAlignment=\"viewStart\"\n        style=\"@style/MwmWidget.TextView.Item\"\n        android:text=\"@string/github\"')
sub('android/app/src/main/res/layout-land/about.xml',
    '          app:layout_constraintStart_toEndOf=\"@+id/donate\"',
    '          app:layout_constraintStart_toStartOf=\"parent\"')

p = 'android/app/src/main/res/xml/prefs_voice_instructions.xml'
s = rd(p)
s = re.sub(r'  <Preference\n      android:enabled=\"true\"\n      android:key=\"@string/pref_tts_info_link\"\n'
           r'(?:      [^\n]*\n)*?      app:iconSpaceReserved=\"false\" />\n', '', s)
assert 'pref_tts_info_link' not in s
wr(p, s)

# 4. Android code.
p = 'android/sdk/src/main/java/app/organicmaps/sdk/util/Constants.java'
s = rd(p)
s = re.sub(r'^ *public static final String (?:MATRIX|MASTODON|LEMMY|BLUESKY|PIXELFED) = .*$\n', '', s, flags=re.M)
s = s.replace('\"https://codeberg.org/comaps/comaps\"', '\"%s\"' % REPO)
wr(p, s)

sub('android/app/src/main/java/app/organicmaps/MwmActivity.java',
    '      mDonatesUrl = Utils.getDonateUrl(getApplicationContext());\n'
    '      if (!mDonatesUrl.isEmpty())\n'
    '        items.add(new MenuBottomSheetItem(R.string.donate, R.drawable.ic_donate, this::onDonateOptionSelected));\n\n', '')

p = 'android/app/src/main/java/app/organicmaps/settings/VoiceInstructionsSettingsFragment.java'
s = rd(p)
s = s.replace('    initTtsLangInfoLink();\n', '')
i = s.index('  private void initTtsLangInfoLink()')
j = s.index('\n  private void initSpeedCamerasPrefs()', i)
wr(p, s[:i] + s[j + 1:])

p = 'android/app/src/main/java/app/organicmaps/help/HelpFragment.java'
s = rd(p)
for line in ['  private String mDonateUrl;\n',
             '    mDonateUrl = Utils.getDonateUrl(requireContext());\n',
             'import android.text.TextUtils;\n',
             'import app.organicmaps.sdk.util.Constants;\n',
             'import com.google.android.material.button.MaterialButton;\n']:
    s = s.replace(line, '')
s = re.sub(r'^ *setupItem\(R\.id\.(?:news|code_repo|mastodon|matrix|lemmy|bluesky|pixelfed|support_us), true, root\);\n',
           '', s, flags=re.M)
s = re.sub(r'^    else if \(id == R\.id\.(?:news|code_repo|mastodon|matrix|lemmy|bluesky|pixelfed|support_us|donate)\)\n[^\n]*\n',
           '', s, flags=re.M)
s = re.sub(r'    final MaterialTextView supportUsView = .*?\n    \}\n\n', '', s, flags=re.S)
s = re.sub(r'    View termOfUseView = .*?\n    privacyPolicyView\.setOnClickListener\(\n[^\n]*\n',
           '    root.findViewById(R.id.privacy_policy)\n'
           '        .setOnClickListener(v -> Utils.openUrl(requireActivity(), getString(R.string.app_site_url)));\n',
           s, count=1, flags=re.S)
wr(p, s)

# 5. iOS code.
wr('iphone/Maps/Model/Social Media.swift', SOCIAL_MEDIA)
p = 'iphone/Maps/UI/Information/InformationView.swift'
s = rd(p)
s = re.sub(r'                    Button \{\n                        openUrl\(URL\(string: \"https://www\.comaps\.app/news/\"\)!\).*?'
           r'                        Label\(\"rate_the_app\", systemImage: \"star\"\)\n                    \}\n'
           r'                    \.tint\(\.alternativeAccent\)\n', '', s, flags=re.S)
s = re.sub(r'                        \n                        Button \{\n                            showTermsOfUse = true.*?'
           r'                        \}\n(?=                        \n                        NavigationLink)', '', s, count=1, flags=re.S)
s = s.replace('\"translated_om_site_url\") + \"privacy/\"', '\"translated_om_site_url\")')
s = re.sub(r'    /// If the therms of use  should be shown in the Safari view\n'
           r'    @State private var showTermsOfUse: Bool = false\n    \n    \n', '', s)
wr(p, s)
