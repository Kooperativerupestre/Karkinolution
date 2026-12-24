# Organisms

Organism code must access world capabilities through `Karkinolution::Organisms::WorldInterface`. Keep direct
`World::World` references and calls inside the interface implementation so motors depend on organism operations
rather than the world's storage and event internals.

The creature attack motor mutates target life and then reports the difference in life through `WorldInterface`.
Recording the before and after values makes the event's damage equal to the life actually lost, including when an
attack's calculated damage exceeds the target's remaining life.
