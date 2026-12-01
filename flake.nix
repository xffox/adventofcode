{
  description = "adventofcode";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs";
    flake-utils.url = "github:numtide/flake-utils";
    test-riddle = {
      url = "github:xffox/test-riddle";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
      test-riddle,
      ...
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
        testPkgs = {
          test-riddle = test-riddle.packages.${system}.default;
        };
        makeShell = (args: pkgs.callPackage ./shell.nix (args // { inherit testPkgs; }));
        adventofcodePkgs = pkgs.callPackage ./build.nix {
          stdenv = pkgs.gccStdenv;
          inherit testPkgs;
        };
        adventofcodeClangPkgs = pkgs.callPackage ./build.nix {
          stdenv = pkgs.clangStdenv;
          inherit testPkgs;
        };
      in
      {
        packages = {
          adventofcode2016 = adventofcodePkgs.adventofcode2016;
          adventofcode2023 = adventofcodePkgs.adventofcode2023;
          adventofcode2023Clang = adventofcodeClangPkgs.adventofcode2023;
          adventofcode2024 = adventofcodePkgs.adventofcode2024;
          adventofcode2025 = adventofcodePkgs.adventofcode2025;
          adventofcode2025Clang = adventofcodeClangPkgs.adventofcode2025;
          adventofcode2026 = adventofcodePkgs.adventofcode2026;
          adventofcode2026Clang = adventofcodeClangPkgs.adventofcode2026;
        };
        devShells = {
          default = makeShell {
            stdenv = pkgs.gccStdenv;
            inherit adventofcodePkgs;
          };
          staticBuild = makeShell {
            stdenv = pkgs.pkgsStatic.gccStdenv;
            inherit adventofcodePkgs;
          };
          clangBuild = makeShell {
            stdenv = pkgs.clangStdenv;
            inherit adventofcodePkgs;
          };
        };
      }
    );
}
