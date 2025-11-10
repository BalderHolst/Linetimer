{
  description = "Flake utils demo";
  inputs.flake-utils.url = "github:numtide/flake-utils";

  outputs = { nixpkgs, flake-utils, ... }:
    flake-utils.lib.eachDefaultSystem (system:
        let
            pkgs = nixpkgs.legacyPackages.${system};
        in
        {
            devShells.default = pkgs.mkShell {
                buildInputs = with pkgs; [
                    minicom
                    micropython
                    cutecom
                    cmake
                    clang-tools
                    picotool
                    gcc-arm-embedded-14
                    pkgsi686Linux.gcc
                    (python3.withPackages (ps: with ps; [ requests flask ]))
                ];
                shellHook = ''
                    ROOT=$(git rev-parse --show-toplevel)
                    export PICO_SDK_PATH=$ROOT/pico-firmware/external/pico-sdk

                '';
            };
        }
    );
}
