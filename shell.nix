{ pkgs, stdenv, cmake, llvmPackages_21, valgrind, gdb, python3, graphviz, ghc
, haskell-language-server, haskellPackages, wxmaxima, nixfmt-classic, testPkgs
, ... }:
pkgs.mkShell.override { stdenv = stdenv; } {
  packages = [
    cmake
    ninja
    llvmPackages_21.clang-tools
    gdb
    valgrind
    (python3.withPackages (p:
      with p; [
        ipython
        sympy
        numpy
        python-lsp-server
        pyflakes
        flake8
        pylint
      ]))
    ghc
    haskell-language-server
    haskellPackages.fourmolu
    testPkgs.test-riddle
    graphviz
    wxmaxima
    nixfmt-classic
  ];
}
