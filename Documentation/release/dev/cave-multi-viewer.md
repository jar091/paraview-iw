## Support multiple viewers in CAVE environments

ParaView can now track multiple simultaneous users in CAVE environments
that have hardware support for this.  When you define your displays in a
pvx file, you can add an optional `ViewerId` attribute (an integer,
starting with 0), and when you do, you can use new render view proxy
api (`IndependentViewers`) to set unique eye transform matrices for
each viewer, in a single property update.

See the new custom python interactor style, `DualTrackerInteractorStyle.py`,
located in `Examples/VR/` subdirectory, for an example of how this can be
used.
