{
  description = "STM32 firmware development shell";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in
    {
      devShells = forAllSystems (system:
        let
          pkgs = import nixpkgs { inherit system; };
        in
        {
          default = pkgs.mkShell {
            packages = with pkgs; [
              gcc-arm-embedded  # arm-none-eabi compiler, debugger, and binutils
              cmake
              ninja
              gnumake
              openocd
              stlink             # st-flash, st-info, st-util
              git
              python3
              clang-tools        # clangd for editor support
            ];

            shellHook = ''
              echo "STM32 development environment ready"
              echo "Compiler: $(command -v arm-none-eabi-gcc)"
              unset SOURCE_DATE_EPOCH
            '';
          };
        });
    };
}
