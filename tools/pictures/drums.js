// own clean: the step sequencer: eight drums with a row of steps each, how hard each hit of the kick is played, and the sound of the kick
await ready(); go('tracks'); await show({ paneH: 560, pane: 'editor' }); await run(); sel('HAMMER'); await wait(300); await jump(sec('ROAR')); sel('HAMMER'); await wait(2600); bye(); await wait(700); return done();
