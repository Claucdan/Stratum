{
  description = "Stratum C++20 development environment";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = { nixpkgs, ... }: {
    devShells = nixpkgs.lib.genAttrs [ "x86_64-linux" "aarch64-linux" ] (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
        mkShell = pkgs.mkShell.override { stdenv = pkgs.llvmPackages.stdenv; };
      in {
        default = mkShell {
          packages = [
            pkgs.cmake
            pkgs.ninja
            pkgs.ccache
            pkgs.llvmPackages.clang-tools
          ];

          shellHook = ''
            export CMAKE_GENERATOR="''${CMAKE_GENERATOR-Ninja}"
            export CMAKE_C_COMPILER_LAUNCHER="''${CMAKE_C_COMPILER_LAUNCHER-ccache}"
            export CMAKE_CXX_COMPILER_LAUNCHER="''${CMAKE_CXX_COMPILER_LAUNCHER-ccache}"
          '';
        };
      });
  };
}
