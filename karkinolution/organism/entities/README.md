# What Is an Entity in Karkinolution?

An entity is not something that can be inferred statically from code or determined through concepts. It is a theoretical model defined by Karkinolution to establish what qualifies as an entity.

The definition is primarily based on the relationship between an object and the lifecycle of creatures. To qualify as an entity, an object must satisfy **all four criteria** described below.

## 1. Having an Explicit Independent Position

An entity must have its own position on the map, independent of any other entity.

For example, an Embryo does not have its own position on the map. It can either exist inside a Uterus, which belongs to a Creature that has its own position, or inside an Egg, which has its own position.

In both cases, the Embryo has an implicit position derived from its host rather than an explicit position of its own.

## 2. Having an Explicit Independent Size

An entity must have its own explicitly defined size on the map, independent of another entity or external object.

This does not mean that its size cannot be influenced by external factors. Nutrition, environmental conditions, and other factors may affect its size.

The requirement is that the object must explicitly possess its own size, rather than inheriting or depending on another object's dimensions.

## 3. Having an Identifier

An entity must have its own unique numerical identifier.

This identifier establishes its independent identity within the simulation.

## 4. Participating in a Creature's Lifecycle

An entity must participate in a creature's lifecycle.

This criterion does not apply to Creature itself, since a Creature is the subject of the lifecycle being considered.

There are three ways an object can satisfy this criterion:

- **Previously was a creature:** For example, a Corpse was previously a living Creature.
- **May become a creature:** For example, an Embryo may eventually develop into a Creature.
- **Actively participates in the process of a creature coming into existence:** For example, an Egg participates in the development and emergence of a Creature.

An object does not need to be a creature itself to participate in a creature's lifecycle.

However, satisfying this criterion alone is insufficient to qualify as an entity.

## Rejected Classes and Their Criteria

The following classes were evaluated against the four criteria but rejected as entities because they fail to satisfy all of them.

| Class | Independent Position | Independent Size | Identifier | Creature Lifecycle | Result |
|---|---|---|---|---|---|
| Embryo | ❌ No | ❌ No | ✅ Yes | ✅ Yes | Rejected |
| Uterus | ❌ No | ❌ No | ❌ No | ✅ Yes | Rejected |
| Creature | ✅ Yes | ✅ Yes | ✅ Yes | N/A | Accepted |
| Corpse | ✅ Yes | ✅ Yes | ✅ Yes | ✅ Yes | Accepted |
| Egg | ✅ Yes | ✅ Yes | ✅ Yes | ✅ Yes | Accepted |

**Important:** Creature, Corpse, and Egg satisfy all applicable criteria. Embryo and Uterus are rejected because they do not satisfy the requirements for independent spatial existence and identity.

The classification is a theoretical specification of Karkinolution's world model. It is not a classification inferred from the current code implementation.