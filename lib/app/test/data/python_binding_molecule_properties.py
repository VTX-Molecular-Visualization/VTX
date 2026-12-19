# Expects the C++ test to have loaded a single bonded system and seeded:
#   - molecule properties "charge" (index * 0.5), "label" ("m<index>"), "count" (index * 10)
#   - a residue property "residueScore"


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def expect_error(error_type, function, message):
    try:
        function()
    except error_type:
        pass
    else:
        raise AssertionError(message)


system = vtx.getSystems()[0]
molecules = system.getMolecules()
require(len(molecules) >= 2, "Expected at least two molecules")

# Read: every molecule exposes exactly the molecule-scope properties, indexed by molecule.
for index in range(len(molecules)):
    molecule = molecules[index]
    require(
        set(molecule.properties) == {"charge", "label", "count"},
        f"Unexpected property names on molecule {index}: {set(molecule.properties)}",
    )
    require(molecule.getProperty("charge") == index * 0.5, f"Unexpected charge on molecule {index}")
    require(molecule.getProperty("label") == f"m{index}", f"Unexpected label on molecule {index}")
    require(molecule.getProperty("count") == index * 10, f"Unexpected count on molecule {index}")
    require(molecule.properties["label"] == f"m{index}", f"Unexpected properties dict on molecule {index}")

# Scopes are isolated: residue and atom handles do not see molecule properties, and vice versa.
first_molecule = molecules[0]
residue = first_molecule.getResidues()[0]
atom = first_molecule.getAtoms()[0]
require(set(residue.properties) == {"residueScore"}, f"Molecule properties leaked to residues: {residue.properties}")
require(atom.properties == {}, f"Molecule properties leaked to atoms: {atom.properties}")
expect_error(KeyError, lambda: first_molecule.getProperty("residueScore"), "Residue property visible on molecule")
expect_error(KeyError, lambda: residue.getProperty("charge"), "Molecule property visible on residue")
expect_error(KeyError, lambda: first_molecule.getProperty("missing"), "Unknown property should raise KeyError")

# Write: only the targeted molecule changes. Ints are promoted for double properties.
edited = molecules[1]
edited.setProperty("charge", 2)
edited.setProperty("count", 3)
edited.setProperty("label", "edited")
require(
    edited.getProperty("charge") == 2.0
    and isinstance(edited.getProperty("charge"), float)
    and edited.getProperty("count") == 3
    and edited.getProperty("label") == "edited",
    "Unexpected edited molecule properties",
)
require(
    first_molecule.getProperty("charge") == 0.0
    and first_molecule.getProperty("count") == 0
    and first_molecule.getProperty("label") == "m0",
    "Editing molecule 1 changed molecule 0",
)

# Write errors: wrong types, unknown names, and names that only exist at another scope.
for name, value in (
    ("count", 3.0),
    ("count", "text"),
    ("label", 1),
    ("missing", 1),
    ("residueScore", 1.0),
):
    expect_error(RuntimeError, lambda: edited.setProperty(name, value), f"Setting {name} to {value!r} should fail")

# The final values are checked from C++ after the script returns.
