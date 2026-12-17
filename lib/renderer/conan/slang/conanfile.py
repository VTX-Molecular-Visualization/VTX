import os

from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.files import copy, get


class SlangConan(ConanFile):
    name = "slang"
    version = "2026.24"
    package_type = "shared-library"
    description = "Slang shading language compiler, prebuilt binaries from the official GitHub releases."
    license = "Apache-2.0 WITH LLVM-exception"
    homepage = "https://github.com/shader-slang/slang"
    settings = "os", "arch", "compiler", "build_type"

    _ASSETS = {
        ("Linux", "x86_64"): (
            "linux-x86_64-glibc-2.28.tar.gz",
            "8b3c87074254079f532c71e27fe3d1af5d085e790560f1e64b7cc609cdc2dc30",
        ),
        ("Linux", "armv8"): (
            "linux-aarch64-glibc-2.28.tar.gz",
            "a729cded86d5583a7a3d946078e6cc8f10d8dbdaca1c7b88f0b607fb781a8a1c",
        ),
        ("Windows", "x86_64"): (
            "windows-x86_64.zip",
            "3866878c106ec82fae7cc2f5e000c588358c23f99f4a89032661085653ae2254",
        ),
        ("Windows", "armv8"): (
            "windows-aarch64.zip",
            "801dd5fcd92fcd48e524632e3fc8c1eda7c9a29eb97c0d1634f52ce6a79c8ad1",
        ),
        ("Macos", "x86_64"): (
            "macos-x86_64.zip",
            "815504bdfe959ca0bda173df2f27bc9088d5377abe91d35da8ff920ddcb3aff4",
        ),
        ("Macos", "armv8"): (
            "macos-aarch64.zip",
            "43547fea11471b7982e2589d1c632b2f055f69416d049bc17c4202f5347d2f0c",
        ),
    }

    def _asset(self):
        key = (str(self.settings.os), str(self.settings.arch))
        if key not in self._ASSETS:
            raise ConanInvalidConfiguration(f"Unsupported Slang platform: {key[0]}/{key[1]}")
        return self._ASSETS[key]

    def validate(self):
        self._asset()

    def package_id(self):
        self.info.settings.rm_safe("compiler")
        self.info.settings.rm_safe("build_type")

    def build(self):
        asset, sha256 = self._asset()
        get(
            self,
            f"https://github.com/shader-slang/slang/releases/download/v{self.version}/slang-{self.version}-{asset}",
            sha256=sha256,
        )

    def package(self):
        for folder in ["bin", "cmake", "include", "lib", "lib64", "LICENSES", "third-party-notices"]:
            copy(self, "*", os.path.join(self.build_folder, folder), os.path.join(self.package_folder, folder))
        copy(self, "LICENSE", self.build_folder, self.package_folder)

    def package_info(self):
        self.cpp_info.set_property("cmake_find_mode", "none")
        if self.settings.os == "Windows":
            self.cpp_info.builddirs = ["cmake"]
        elif self.settings.os == "Linux":
            self.cpp_info.builddirs = ["lib64/cmake/slang"]
        else:
            self.cpp_info.builddirs = ["lib/cmake/slang"]
        self.cpp_info.bindirs = ["bin"]
        self.cpp_info.libdirs = ["lib"]
