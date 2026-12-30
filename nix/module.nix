# The same module for NixOS and Home Manager; they only differ in where packages go.
packagesPath:
{ config, lib, pkgs, ... }:

let
  cfg = config.programs.the-pilgrims-progress-demo;
in
{
  options.programs.the-pilgrims-progress-demo = {
    enable = lib.mkEnableOption "The Pilgrim's Progress: The Video Game Demo (2011), with Wine. The game itself is added afterwards, with `the-pilgrims-progress-demo install`";

    gameFolder = lib.mkOption {
      type = lib.types.nullOr lib.types.str;
      default = null;
      example = "$HOME/Games/ThePilgrimsProgressDemo";
      description = "The folder the game and your progress are kept in. null means ~/.local/share/the-pilgrims-progress-demo.";
    };

    package = lib.mkOption {
      type = lib.types.package;
      default = pkgs.callPackage ../package.nix { inherit (cfg) gameFolder; };
      defaultText = lib.literalExpression "pkgs.callPackage ./package.nix { inherit (config.programs.the-pilgrims-progress-demo) gameFolder; }";
      description = "The package with the launcher, the app menu entry and the icon.";
    };
  };

  config = lib.mkIf cfg.enable (lib.setAttrByPath packagesPath [ cfg.package ]);
}
