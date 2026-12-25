// What is printed on the keys of this Mac, by their place, in the layout that is chosen now: for the letters on the keys of Musical Typing (web/js/typing.js), which plays by place, and for the keys that go with Option (acts.js). A web page can't ask for it itself.
#import "control.h"
#import "util.h"
#import <Carbon/Carbon.h>

namespace ch {
// { KeyA: "A", … } as the Mac names it in the layout l. Where nothing is printed, there is nothing
static NSDictionary *capsOf(const UCKeyboardLayout *l) {
  static const std::pair<const char *, int> K[] = {{"KeyA", kVK_ANSI_A}, {"KeyS", kVK_ANSI_S}, {"KeyD", kVK_ANSI_D}, {"KeyF", kVK_ANSI_F}, {"KeyG", kVK_ANSI_G}, {"KeyH", kVK_ANSI_H}, {"KeyJ", kVK_ANSI_J}, {"KeyK", kVK_ANSI_K}, {"KeyL", kVK_ANSI_L}, {"Semicolon", kVK_ANSI_Semicolon}, {"Quote", kVK_ANSI_Quote}, {"KeyZ", kVK_ANSI_Z}, {"KeyX", kVK_ANSI_X}, {"KeyC", kVK_ANSI_C}, {"KeyV", kVK_ANSI_V}, {"KeyB", kVK_ANSI_B}, {"KeyE", kVK_ANSI_E}, {"KeyI", kVK_ANSI_I}, {"KeyM", kVK_ANSI_M}, {"KeyN", kVK_ANSI_N}, {"KeyO", kVK_ANSI_O}, {"KeyP", kVK_ANSI_P}, {"KeyQ", kVK_ANSI_Q}, {"KeyR", kVK_ANSI_R}, {"KeyT", kVK_ANSI_T}, {"KeyU", kVK_ANSI_U}, {"KeyW", kVK_ANSI_W}, {"KeyY", kVK_ANSI_Y}, {"Comma", kVK_ANSI_Comma}, {"Period", kVK_ANSI_Period}, {"Slash", kVK_ANSI_Slash}};
  NSMutableDictionary *o = [NSMutableDictionary new]; if (l) for (auto &[n, k] : K) { UInt32 dead = 0; UniChar s[4]; UniCharCount m = 0; if (!UCKeyTranslate(l, (UInt16)k, kUCKeyActionDisplay, 0, LMGetKbdType(), kUCKeyTranslateNoDeadKeysMask, &dead, 4, &m, s) && m) o[@(n)] = [NSString stringWithCharacters:s length:m]; } return o;
}
static const UCKeyboardLayout *layoutOf(TISInputSourceRef s) { CFDataRef d = s ? (CFDataRef)TISGetInputSourceProperty(s, kTISPropertyUnicodeKeyLayoutData) : nullptr; return d ? (const UCKeyboardLayout *)CFDataGetBytePtr(d) : nullptr; }
// CHIMERA_DAW_LAYOUT=com.apple.keylayout.German, for the tests: that one, instead of the one that is chosen. Nothing is changed on the Mac
NSDictionary *Control::keycaps() {
  if (const char *want = getenv("CHIMERA_DAW_LAYOUT"); want && *want) { NSArray *l = CFBridgingRelease(TISCreateInputSourceList((__bridge CFDictionaryRef)@{(__bridge NSString *)kTISPropertyInputSourceID: @(want)}, true)); return capsOf(l.count ? layoutOf((__bridge TISInputSourceRef)l[0]) : nullptr); }
  TISInputSourceRef s = TISCopyCurrentKeyboardLayoutInputSource(); NSDictionary *o = capsOf(layoutOf(s)); if (s) CFRelease(s); return o;
}
}  // namespace ch
