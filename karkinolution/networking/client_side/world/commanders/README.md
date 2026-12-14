# World Commanders

World commanders coordinate client requests with updates to the local client-side world model.

Every commander operation that changes server-side world state must have a test proving that the corresponding local
world state is synchronized through that commander. Tests should exercise the real request path and assert an observable
state change in the client-side world.
