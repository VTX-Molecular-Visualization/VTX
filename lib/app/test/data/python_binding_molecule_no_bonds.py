# Expects the C++ test to have loaded no_bonds_ions.pdb: three far apart ions, no bonds (Molecules::noBonds).
# In that case the API exposes one molecule per atom, with molecule index == atom index.
# Every failed check is collected so a single run reports all inconsistencies.

failures = []


def check(condition, message):
    if not condition:
        failures.append(message)


system = vtx.getSystems()[0]
atoms = system.getAtoms()
molecules = system.getMolecules()

# Shape: one single-atom molecule per atom, and atom <-> molecule round trip.
check(len(molecules) == len(atoms), f"Expected {len(atoms)} molecules, got {len(molecules)}")
for index in range(min(len(molecules), len(atoms))):
    molecule = molecules[index]
    check(molecule.atomCount == 1, f"Molecule {index}: atomCount is {molecule.atomCount}, expected 1")
    molecule_atoms = molecule.getAtoms()
    check(
        len(molecule_atoms) == 1 and molecule_atoms[0].index == index,
        f"Molecule {index}: getAtoms() does not return atom {index}",
    )
    check(atoms[index].getMolecule().index == index, f"Atom {index}: getMolecule() is not molecule {index}")

# Selection: selecting a molecule must select the atom that getAtoms() reports.
target = molecules[1]
target.setSelected()
check(atoms[1].isSelected(), "molecule.setSelected() did not select its atom")
check(target.isSelected(), "molecule.isSelected() is False right after molecule.setSelected()")
check(not atoms[0].isSelected() and not atoms[2].isSelected(), "molecule.setSelected() selected other atoms")

# Selection state read back from the atom side.
atoms[2].setSelected()
check(molecules[2].isSelected(), "molecule.isSelected() is False although its atom is selected")
vtx.clearSelection()

# Visibility: hiding a molecule must hide its atom.
target.setVisible(False)
check(not atoms[1].isVisible(), "molecule.setVisible(False) did not hide its atom")
check(not target.isVisible(), "molecule.isVisible() is True right after molecule.setVisible(False)")
target.setVisible(True)
check(atoms[1].isVisible(), "molecule.setVisible(True) did not restore its atom")

if failures:
    raise AssertionError("No-bond molecule API inconsistencies:\n  - " + "\n  - ".join(failures))
