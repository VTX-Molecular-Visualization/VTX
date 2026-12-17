import glob
import os
import shutil

from conan import ConanFile
from conan.errors import ConanException, ConanInvalidConfiguration
from conan.tools.files import copy, get


class VelopackConan(ConanFile):
    name = "velopack"
    version = "1.2.0"
    package_type = "static-library"
    description = "Velopack C/C++ library, prebuilt static libraries from the official GitHub releases."
    license = "MIT"
    homepage = "https://github.com/velopack/velopack"
    settings = "os", "arch", "compiler", "build_type"

    _SHA256 = "547262ed7a1ab1ff62f580aa53851ede2f1a451ac61b8974eb7bc01117488835"

    _ARCHS = {
        "x86_64": "x64",
        "armv8": "arm64",
    }

    def _lib_filename(self):
        os_name = str(self.settings.os)
        arch = self._ARCHS.get(str(self.settings.arch))
        if arch is not None:
            if os_name == "Windows":
                return f"velopack_libc_win_{arch}_msvc.lib"
            if os_name == "Linux":
                return f"velopack_libc_linux_{arch}_gnu.a"
            if os_name == "Macos":
                return f"velopack_libc_osx_{arch}_gnu.a"
        raise ConanInvalidConfiguration(f"Unsupported Velopack platform: {os_name}/{self.settings.arch}")

    def validate(self):
        self._lib_filename()

    def package_id(self):
        self.info.settings.rm_safe("compiler")
        self.info.settings.rm_safe("build_type")

    def build(self):
        get(
            self,
            f"https://github.com/velopack/velopack/releases/download/{self.version}/velopack_libc_{self.version}.zip",
            sha256=self._SHA256,
        )

    def _find_lib(self):
        filename = self._lib_filename()
        for candidate in [filename, f"lib{filename}"]:
            matches = glob.glob(os.path.join(self.build_folder, "**", candidate), recursive=True)
            if matches:
                return matches[0]
        raise ConanException(f"Velopack library {filename} not found in the release archive")

    def package(self):
        include_folder = os.path.join(self.package_folder, "include")
        for header in ["Velopack.h", "Velopack.hpp"]:
            if not copy(self, f"*{header}", self.build_folder, include_folder, keep_path=False):
                raise ConanException(f"Velopack header {header} not found in the release archive")

        lib_folder = os.path.join(self.package_folder, "lib")
        os.makedirs(lib_folder, exist_ok=True)
        packaged_name = "velopack.lib" if self.settings.os == "Windows" else "libvelopack.a"
        shutil.copy2(self._find_lib(), os.path.join(lib_folder, packaged_name))

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "velopack")
        self.cpp_info.set_property("cmake_target_name", "velopack::velopack")
        self.cpp_info.libs = ["velopack"]
        if self.settings.os == "Windows":
            self.cpp_info.system_libs = ["ntdll"]
