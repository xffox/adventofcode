{
  pkgs,
  stdenv,
  cmake,
  ninja,
  clang-tools,
  valgrind,
  gdb,
  python3,
  graphviz,
  ghc,
  haskell-language-server,
  haskellPackages,
  hpack,
  cabal-install,
  wxmaxima,
  nixfmt,
  testPkgs,
  ...
}:
pkgs.mkShell.override { stdenv = stdenv; } {
  packages = [
    cmake
    ninja
    clang-tools
    gdb
    valgrind
    (python3.withPackages (
      p: with p; [
        ipython
        sympy
        numpy
        python-lsp-server
        pyflakes
        flake8
        pylint
      ]
    ))
    ghc
    haskell-language-server
    haskellPackages.fourmolu
    testPkgs.test-riddle
    graphviz
    wxmaxima
    nixfmt
    # TODO: for Haskell build
    hpack
    cabal-install
  ];
}
