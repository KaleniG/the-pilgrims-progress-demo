{ lib
, stdenv
, makeWrapper
, makeDesktopItem
, copyDesktopItems
, winePackages
  # Not called "wine", or callPackage would fill in the stable 11.0.
, winePackage ? (if lib.versionAtLeast winePackages.stable.version "11.21" then winePackages.stable else winePackages.unstable)
, coreutils
, findutils
, gnugrep
, gnused
, libnotify
, p7zip
, util-linux
, xdotool
, xwayland
  # Where the game is kept, e.g. "$HOME/Games/ThePilgrimsProgressDemo".
  # null: ~/.local/share/the-pilgrims-progress-demo
, gameFolder ? null
}:

let
  wrapperArgs = [
    "--set" "THEPILGRIMSPROGRESSDEMO_PACKAGED" "1"
    "--prefix" "PATH" ":" (lib.makeBinPath [
      winePackage coreutils findutils gnugrep gnused libnotify p7zip util-linux xdotool xwayland
    ])
  ] ++ lib.optionals (gameFolder != null) [
    # Double quotes, so that $HOME in it works.
    "--run" ''export THEPILGRIMSPROGRESSDEMO_DIR="''${THEPILGRIMSPROGRESSDEMO_DIR:-${gameFolder}}"''
  ];
in
stdenv.mkDerivation {
  pname = "the-pilgrims-progress-demo";
  version = "1.0.0";

  src = lib.fileset.toSource {
    root = ./.;
    fileset = lib.fileset.unions [ ./the-pilgrims-progress-demo ./icon.png ];
  };

  nativeBuildInputs = [ makeWrapper copyDesktopItems ];
  dontConfigure = true;
  dontBuild = true;

  desktopItems = [
    (makeDesktopItem {
      name = "the-pilgrims-progress-demo";
      desktopName = "The Pilgrim's Progress: The Video Game Demo";
      comment = "The first part of Christian's journey";
      exec = "the-pilgrims-progress-demo";
      icon = "the-pilgrims-progress-demo";
      categories = [ "Game" ];
      startupWMClass = "stdrt.exe";
    })
  ];

  installPhase = ''
    runHook preInstall
    install -Dm755 the-pilgrims-progress-demo $out/bin/the-pilgrims-progress-demo
    install -Dm644 icon.png $out/share/icons/hicolor/256x256/apps/the-pilgrims-progress-demo.png
    runHook postInstall
  '';

  postFixup = ''
    wrapProgram $out/bin/the-pilgrims-progress-demo ${lib.escapeShellArgs wrapperArgs}
  '';

  meta = {
    description = "Setup and launcher for The Pilgrim's Progress: The Video Game Demo (2011) with Wine; the game itself is not included";
    homepage = "https://github.com/KaleniG/the-pilgrims-progress-demo";
    license = lib.licenses.mit;
    mainProgram = "the-pilgrims-progress-demo";
    platforms = [ "x86_64-linux" ];
  };
}
