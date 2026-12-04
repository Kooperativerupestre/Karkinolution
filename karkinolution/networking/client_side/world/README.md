# Client-side world synchronization

Everything in this directory is optional in principle. These components exist to facilitate synchronization on the
client side. Features are developed on demand: the app's needs reveal which synchronization support is necessary.

The system interpreters are the only functions here that are not recommended for direct use. `SynchronizedClient`
encapsulates those rules, exposing the client functionality needed by callers together with a synchronized interface
to the system layer.
