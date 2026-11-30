from conan import ConanFile


class CelesteLiek(ConanFile):

    settings = "os", "compiler", "build_type", "arch"
    requires = "glad/2.0.8", "stb/cci.20240531"
    default_options = {
        "glad/*:gl_version": "3.3",
        "glad/*:gl_profile": "core",
        "glad/*:no_loader": False,
    }

    generators = "CMakeDeps", "CMakeToolchain"
