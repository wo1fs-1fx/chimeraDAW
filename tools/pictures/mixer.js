// orchard clean: the mixer: a strip for every track with its sends, its pan, a fader and a meter, at the right end the Stereo Out, and beside it the Master with the loudness and the faders of the five parts
await ready(); go('tracks'); await run(); await show({ pane: 'mixer', paneH: 560, insp: false }); await drop(6); sel('BASS'); await wait(3200); bye(); await wait(700); return done(ids());
