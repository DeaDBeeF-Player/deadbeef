// Compiled to assembly by meson/features: a message send must not call objc_msg_lookup_sender, which the runtime of
// ApeKitten doesn't have (old clang emits it for -fobjc-runtime=gnustep-2.0).

@interface Probe
+ (void)probe;
@end

void
send_probe (void) {
    [Probe probe];
}
