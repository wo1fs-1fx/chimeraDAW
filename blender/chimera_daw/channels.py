"""The channels: what each one is called, what it does, and how it is worked out from what the DAW says."""

# name: (label, kind, what it is)
#   hit     1 at the moment of the sound, then it falls           pulse  the same, counted from the beat
#   level   how loud, or how much                                  count  only goes up
#   state   on or off, or a number that steps
CHANNELS = {
    'kick': ('Kick', 'hit', 'The kick drum: up at once, then falling'),
    'snare': ('Snare', 'hit', 'The snare'),
    'clap': ('Clap', 'hit', 'Claps'),
    'hats': ('Hats', 'hit', 'Closed hi-hats'),
    'open': ('Open Hat', 'hit', 'Open hi-hats'),
    'ride': ('Ride', 'hit', 'Ride cymbals'),
    'toms': ('Toms', 'hit', 'Toms'),
    'rim': ('Rim', 'hit', 'Rim shots'),
    'drums': ('Drums', 'level', 'How loud the drums are'),
    'bass': ('Bass', 'level', 'How loud the bass is'),
    'vocals': ('Vocals', 'level', 'How loud the voices are'),
    'synth': ('Synth', 'level', 'How loud the synths are'),
    'other': ('Other', 'level', 'How loud pads, air and everything else is'),
    'fx': ('FX', 'level', 'How loud risers, impacts and effects are'),
    'mix': ('Mix', 'level', 'How loud the whole song is'),
    'beat': ('Beat', 'count', 'Beats so far: 4 more with every bar. Good for anything that turns steadily'),
    'beat_pulse': ('Beat Pulse', 'pulse', 'Up on every beat, then falling'),
    'bar_pulse': ('Bar Pulse', 'pulse', 'Up on the first beat of every bar, then falling'),
    'bar': ('Bar', 'count', 'How many bars into the song'),
    'duck': ('Duck', 'level', 'How far the kick is pushing everything else down'),
    'energy': ('Energy', 'level', 'The Energy knob of the section'),
    'bright': ('Bright', 'level', 'The Bright knob of the section'),
    'tension': ('Tension', 'level', 'The Tension knob of the section'),
    'drop': ('Drop', 'state', '1 in a drop, else 0'),
    'build': ('Build', 'state', 'From 0 to 1 over a build, else 0'),
    'calm': ('Calm', 'state', '1 in calm sections and breaks, else 0'),
    'section': ('Section', 'state', 'Which section is playing, counted from 0'),
    'kick_acc': ('Kicks Added Up', 'count', 'Goes up a little with every kick and never down. Good for turning a step at a time'),
}
BANDS = ['band_%02d' % i for i in range(16)]
CHANNELS.update((b, ('Band %d' % (i + 1), 'level', 'Spectrum, band %d of 16, from the lows to the highs' % (i + 1))) for i, b in enumerate(BANDS))

MAIN = ('kick', 'snare', 'hats', 'drums', 'bass', 'vocals', 'synth', 'mix')           # the ones with a bar in the panel
A_KICK = .0538                                                                        # what one full kick adds to kick_acc: exp(-4 t / .18), summed up sixty times a second


def label(name):
    return CHANNELS[name][0] if name in CHANNELS else name


def kind(name):
    return CHANNELS[name][1]


def rest():
    """The channels with nothing playing. What only counts up stays where it is: things stop, and don't jump back."""
    return {c: 0.0 for c in CHANNELS if kind(c) != 'count'}


def now(n):
    """Every channel from what the link just took (link.Now)."""
    v = {k: min(max(n.ch.get(k, 0.0), 0.0), 1.0) for k in CHANNELS if kind(k) != 'count'}
    v['section'] = float(n.section)
    v['beat'], v['bar'], v['kick_acc'] = n.beat, n.pos / 4, n.ch.get('kick_acc', 0.0)
    v.update(zip(BANDS, n.bands))
    return v
