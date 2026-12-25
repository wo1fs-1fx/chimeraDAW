// The outputs of this Mac, and which one was chosen in Settings. Nothing here opens one: it only asks which there are.
#import "speakers.h"
#import "util.h"

namespace ch {
static std::string deviceText(AudioDeviceID d, AudioObjectPropertySelector what) { CFStringRef s = nullptr; UInt32 z = sizeof s; AudioObjectPropertyAddress a = {what, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain}; if (AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, &s) || !s) return ""; return U((__bridge_transfer NSString *)s); }
static bool playsOut(AudioDeviceID d) { AudioObjectPropertyAddress a = {kAudioDevicePropertyStreams, kAudioObjectPropertyScopeOutput, kAudioObjectPropertyElementMain}; UInt32 z = 0; return !AudioObjectGetPropertyDataSize(d, &a, 0, nullptr, &z) && z >= sizeof(AudioStreamID); }
static bool hidden(AudioDeviceID d) { UInt32 v = 0, z = 4; AudioObjectPropertyAddress a = {kAudioDevicePropertyIsHidden, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain}; return !AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, &v) && v; }

std::vector<Speaker> speakerList() {
  std::vector<Speaker> o; AudioObjectPropertyAddress a = {kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain}; UInt32 z = 0; if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &a, 0, nullptr, &z) || !z) return o; std::vector<AudioDeviceID> v(z / sizeof(AudioDeviceID)); if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, nullptr, &z, v.data())) return o; v.resize(z / sizeof(AudioDeviceID));
  for (AudioDeviceID d : v) if (playsOut(d) && !hidden(d)) { Speaker s; s.id = d; s.uid = deviceText(d, kAudioDevicePropertyDeviceUID); s.name = cut(deviceText(d, kAudioObjectPropertyName), 80); if (!s.uid.empty() && !s.name.empty()) o.push_back(s); } return o;
}
Speaker speakerMac() { Speaker s; UInt32 z = sizeof s.id; AudioObjectPropertyAddress a = {kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain}; if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, nullptr, &z, &s.id) || !s.id) return {}; s.uid = deviceText(s.id, kAudioDevicePropertyDeviceUID); s.name = cut(deviceText(s.id, kAudioObjectPropertyName), 80); return s; }
AudioDeviceID speakerId(const std::string &uid) { if (!uid.empty()) for (auto &s : speakerList()) if (s.uid == uid) return s.id; return 0; }
Sound soundWish() {
  const char *h = getenv("CHIMERA_DAW_HOME"); const std::string dir = h ? h : U([NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES)[0] stringByAppendingPathComponent:@"Chimera DAW"]); NSData *d = [NSData dataWithContentsOfFile:N(dir + "/settings.json")]; NSDictionary *j = O(d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil);
  Sound s; s.uid = U(j[@"out"]); s.name = cut(U(j[@"outName"]), 80); const int f = I(j[@"frames"], 512); for (int b : BLOCKS) if (b == f) s.frames = f; return s;
}
}  // namespace ch
