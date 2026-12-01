{ stdenv, cmake, ninja, haskellPackages, testPkgs }: {
  adventofcode2016 = haskellPackages.developPackage { root = ./2016; };
  adventofcode2023 = stdenv.mkDerivation {
    name = "adventofcode2023";
    src = ./2023;
    nativeBuildInputs = [ cmake ];
    nativeCheckInputs = [ testPkgs.test-riddle ];
    doCheck = true;
  };
  adventofcode2024 = stdenv.mkDerivation {
    name = "adventofcode2024";
    src = ./2024;
    nativeBuildInputs = [ cmake ];
    nativeCheckInputs = [ testPkgs.test-riddle ];
    doCheck = true;
  };
  adventofcode2025 = stdenv.mkDerivation {
    name = "adventofcode2025";
    src = ./2025;
    nativeBuildInputs = [ cmake ];
    nativeCheckInputs = [ testPkgs.test-riddle ];
    doCheck = true;
  };
  adventofcode2026 = stdenv.mkDerivation {
    name = "adventofcode2026";
    src = ./2026;
    nativeBuildInputs = [ cmake ninja ];
    nativeCheckInputs = [ testPkgs.test-riddle ];
    doCheck = true;
  };
}
