{
  description = "The Pilgrim's Progress: The Video Game Demo (2011), on today's Linux";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.11";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAll (pkgs: rec {
        the-pilgrims-progress-demo = pkgs.callPackage ./package.nix { };
        default = the-pilgrims-progress-demo;
      });

      overlays.default = final: _prev: {
        the-pilgrims-progress-demo = final.callPackage ./package.nix { };
      };

      # programs.the-pilgrims-progress-demo.enable = true;
      nixosModules.default = import ./nix/module.nix [ "environment" "systemPackages" ];
      homeManagerModules.default = import ./nix/module.nix [ "home" "packages" ];

      checks = forAll (pkgs: {
        build = self.packages.${pkgs.stdenv.hostPlatform.system}.default;
        shellcheck = pkgs.runCommand "shellcheck" { } ''
          ${pkgs.shellcheck}/bin/shellcheck ${./the-pilgrims-progress-demo} ${./make-zip}
          touch $out
        '';
      });
    };
}
