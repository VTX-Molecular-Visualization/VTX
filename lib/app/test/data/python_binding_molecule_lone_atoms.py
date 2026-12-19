# Expects the C++ test to have loaded 2qwo.pdb: a bonded system that also holds lone atoms,
# such as oxygen-only HOH waters, that are bonded to nothing.
# Lone atoms are deliberately not stored as molecules (memory): getMolecule() on them raises IndexError.
# Every failed check is collected so a single run reports all inconsistencies.

failures = []


def check(condition, message):
    if not condition:
        failures.append(message)


def molecule_of(handle, label):
    try:
        return handle.getMolecule()
    except IndexError as error:
        failures.append(f"{label}: getMolecule() raised IndexError ({error})")
        return None


def expect_no_molecule(handle, label):
    try:
        molecule = handle.getMolecule()
    except IndexError:
        return
    failures.append(f"{label}: getMolecule() returned molecule {molecule.index}, expected IndexError")


def atom_indices(molecule):
    return {atom.index for atom in molecule.getAtoms()}


system = vtx.getSystems()[0]
atoms = system.getAtoms()
molecules = system.getMolecules()
atom_count = len(atoms)

# Partition: molecules are disjoint. Atoms outside every molecule are the lone atoms.
owner = {}
for molecule in molecules:
    for index in atom_indices(molecule):
        check(index not in owner, f"Atom {index} is in molecules {owner.get(index)} and {molecule.index}")
        owner[index] = molecule.index
lone = [index for index in range(atom_count) if index not in owner]
check(lone, "Test data changed: 2qwo should hold lone atoms")

# Molecule atoms: getMolecule() returns the molecule that holds the atom (sampled, one main-thread call each).
for index in sorted(owner)[:: max(1, len(owner) // 20)]:
    label = f"Atom {index}"
    molecule = molecule_of(atoms[index], label)
    if molecule is not None:
        check(index in atom_indices(molecule), f"{label}: getMolecule() returned molecule {molecule.index} without it")

# Lone atoms: getMolecule() raises IndexError (sampled across the whole lone range).
for index in lone[:: max(1, len(lone) // 20)]:
    expect_no_molecule(atoms[index], f"Lone atom {index}")

# Oxygen-only water: a lone atom, so neither the atom nor its residue has a molecule.
water = next((residue for residue in reversed(list(system.getResidues())) if residue.name == "HOH"), None)
check(water is not None, "Test data changed: no HOH residue in 2qwo")
if water is not None:
    water_atoms = water.getAtoms()
    check(len(water_atoms) == 1, f"Test data changed: water residue {water.index} has {len(water_atoms)} atoms")
    check(water_atoms[0].index in lone, f"Water oxygen {water_atoms[0].index} is in a molecule")
    expect_no_molecule(water_atoms[0], f"Water oxygen {water_atoms[0].index}")
    expect_no_molecule(water, f"Water residue {water.index}")

# Bonds: a bond belongs to the molecule of both of its atoms.
bond = system.getBond(0)
if not hasattr(bond, "getMolecule"):
    failures.append("Bond.getMolecule() is declared in C++ (types.hpp) but not bound")
else:
    check(
        bond.getMolecule().index == bond.getFirstAtom().getMolecule().index == bond.getSecondAtom().getMolecule().index,
        "Bond.getMolecule() does not match its atoms' molecule",
    )

if failures:
    raise AssertionError("Lone-atom molecule API inconsistencies:\n  - " + "\n  - ".join(failures))
