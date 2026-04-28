
from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout
from version import GitVersion

class GuiRngConan(ConanFile):
    name = "GuiRng"
    license = "QotLabs"
    author = "QotLabs"
    description = "GUI for RNG dev board"
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False], "fPIC": [True, False], "fPIE": [True, False]}
    default_options = {"shared": False, "fPIC": True, "fPIE": True, "qt/*:shared": True}

    generators = "CMakeDeps"
    exports = ["CMakeLists.txt", "version.py", "cmake/*"]

    def set_version(self):
        self.version = "0.0.0.0"

    def requirements(self):
        self.requires("fmt/8.0.1")
        self.requires("spdlog/1.9.2")
        self.requires("boost/1.84.0")
        self.requires("libusb/1.0.24")
        self.requires("qt/5.15.16")

    def generate(self):
        tc = CMakeToolchain(self)
        tc.variables["VERSION"] = self.version
        version = self.version.split('.')
        tc.variables["VERSION_MAJOR"] = version[0]
        tc.variables["VERSION_MINOR"] = version[1]
        tc.variables["VERSION_PATCH"] = version[2]
        tc.variables["VERSION_TWEAK"] = version[3]

        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def layout(self):
        cmake_layout(self)

