
1. Slik viser du kun atomer uten bindinger

I RasMol er bindinger og atomer to separate visningslag:
• Små atomkuler uten streker (vanligst for oversikt): Skriv wireframe off og deretter spacefill 60 (eller spacefill 80) i kommandolinjen nederst.
• Fullstørrelse van der Waals-kuler: Skriv wireframe off og spacefill (eller velg Spacefill i Display-menyen, som skjuler bindingene automatisk fordi kulene dekker dem).

bruk musehjulet for å zoome inn eller zoome ut

Installere rasmol:
Hvis du vil bruke programmet fra hvor som helst i systemet eller åpne .pdb-filer direkte fra filbehandleren i Cinnamon, kan du installere binærfilen systemvidt med:
    bash
    sudo install -Dm755 rasmol /usr/local/bin/rasmol


For å få «Åpne med RasMol» på høyreklikkmenyen i Cinnamon (Nemo), installerer du rasmol i /usr/local/bin/ og oppretter en rasmol.desktop-fil knyttet til MIME-typen chemical/x-pdb.

1. Installer rasmol og opprett .desktop-oppføringen

Kjør denne blokken i terminalen fra prosjektmappen din:
bash
sudo install -Dm755 rasmol /usr/local/bin/rasmol

mkdir -p ~/.local/share/applications

cat << 'EOF' > ~/.local/share/applications/rasmol.desktop
[Desktop Entry]
Type=Application
Name=RasMol 2.6
GenericName=Molecular Graphics Visualiser
Comment=Visualiser 3D-molekylstrukturer (PDB)
Exec=/usr/local/bin/rasmol %f
Icon=applications-science
Terminal=false
Categories=Science;Chemistry;Education;
MimeType=chemical/x-pdb;chemical/x-mdl-molfile;chemical/x-xyz;
EOF

update-desktop-database ~/.local/share/applications
Vær forsiktig når du bruker koden

Hvorfor dette oppsettet fungerer sømløst i Cinnamon

• Terminal=false: Siden vi bygde inn både toppmeny og kommandolinje direkte i SDL2-vinduet, trenger ikke Cinnamon å åpne et ekstra terminalvindu i bakgrunnen når du dobbeltklikker eller høyreklikker på en fil.
• %f i Exec=: Sender den fulle filstien til den valgte .pdb-filen direkte inn i RasMol ved oppstart.
• chemical/x-pdb: Er den offisielle MIME-typen for Protein Data Bank-filer i Arch Linux (shared-mime-info), slik at Nemo umiddelbart kjenner igjen .pdb- og .ent-filer.

2. Slik velger du RasMol i filbehandleren (Nemo)

1. Høyreklikk på en .pdb-fil (for eksempel 1CRN.pdb) i filbehandleren.
2. Velg Åpne med → RasMol 2.6 (hvis den ikke ligger øverst første gang, klikk Annet program... og velg RasMol 2.6).
3. (Valgfritt) Klikk Bruk som standard i samme vindu hvis du vil at alle .pdb-filer skal åpnes i RasMol ved dobbeltklikk.



(Tips når du åpner 4HHB.pdb: Skriv ribbons og deretter select hem; wireframe 80; select fe; spacefill 300; color yellow i bunnlinjen – da ser du proteinkjedene som bånd og de fire jernatomene som store gule kuler du kan klikke rett på.)
