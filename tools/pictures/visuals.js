// orchard clean: Ossuary with a giant chrome hornet, and the panel with three effects
await ready(); go('visuals'); await run(); await drop(8); if (!VZ.dock) act('visFx'); await vis('crypt'); VZ.fx = [['split', .6, 'snare'], ['dots', .4, 'build'], ['heat', .4, 'bass']].map(([id, amt, by]) => ({ id, amt, by, on: true, now: 0 })); await wait(3000); await until(() => here() - beat(kinds(2)[0]) > 25.6, 9000);          /* a beat is a niche: the hornet is close on the third beat of the seventh bar */
 bye(); await wait(30); return done(`${VZ.now} ${VZ.fx.map(f => f.id).join('+')}`);
