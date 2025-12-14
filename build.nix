{ stdenv, cmake, testPkgs }:
{
  adventofcode2023 = stdenv.mkDerivation {
    name = "adventofcode2023";
    src = ./2023;
    nativeBuildInputs = [
      cmake
    ];
    nativeCheckInputs = [
      testPkgs.test-riddle
    ];
    doCheck = true;
  };
  adventofcode2025 = stdenv.mkDerivation {
    name = "adventofcode2025";
    src = ./2025;
    nativeBuildInputs = [
      cmake
    ];
    nativeCheckInputs = [
      testPkgs.test-riddle
    ];
    doCheck = true;
  };
}
