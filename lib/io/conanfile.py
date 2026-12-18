from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout, CMakeToolchain
from conan.tools.env import VirtualRunEnv

def config_options_assimp(p_conanFile : ConanFile):
    p_conanFile.options["assimp"].with_3mf_exporter = False

class VTXIORecipe(ConanFile):
    name = "vtx_io"
    version = "1.0"
    package_type = "library"
    
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False], "fPIC": [True, False], "test": [True, False]}
    default_options = {"shared": False, "fPIC": True, "test": False}
    
    generators = "CMakeDeps"
    
    exports_sources = "CMakeLists.txt", "src/*", "include/*", "cmake/*", "test/*"
        
    def requirements(self):
        self.requires("vtx_util/1.0")
        self.requires("vtx_core/1.0")
        self.requires("chemfiles/2026.02.5")
        self.requires("assimp/6.0.5")
        self.requires("minizip/1.3.2", force=True)
        self.requires("nlohmann_json/3.12.0", transitive_headers=True)
        self.requires("catch2/3.16.1")
        
    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC
        config_options_assimp(self)

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["VTX_BUILD_TESTS"] = "ON" if self.options.test else "OFF"
        tc.generate()
        VirtualRunEnv(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self.options.test == True:
            cmake.ctest(["--output-on-failure"])

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ["vtx_io"]

