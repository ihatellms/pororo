{
  description = "Pororo - Terminal pomodoro timer";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAllSystems (pkgs: {
        default = pkgs.stdenv.mkDerivation {
          pname = "pororo";
          version = "0.3";
          src = ./.;
          nativeBuildInputs = with pkgs; [
            autoreconfHook
            autoconf-archive
            pkg-config
            texinfo
          ];
          buildInputs = with pkgs; [ ncurses ]
            ++ pkgs.lib.optionals pkgs.stdenv.isLinux [ glib libxcb ];
          nativeCheckInputs = with pkgs; [ gtest ];
          doCheck = true;
          meta = {
            description = "Terminal pomodoro timer";
            homepage = "https://github.com/ihatellms/pororo";
            license = pkgs.lib.licenses.gpl3Plus;
            mainProgram = "pororo";
          };
        };
      });
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          inputsFrom = [ self.packages.${pkgs.system}.default ];
        };
      });
    };
}
