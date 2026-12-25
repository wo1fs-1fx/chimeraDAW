// orchard clean: Auto Song under the tracks of a song it made
await ready(); go('tracks'); await run(); await show({ loops: true, pane: 'auto' }); sel('BREAK'); act('fit'); await wait(500); await drop(4); await wait(1800); bye(); await wait(700); return done(ids().slice(0, 300));
