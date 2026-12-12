#!/usr/bin/env python3

import gi
import subprocess
import platform
import os

from pathlib import Path

gi.require_version("Gtk", "3.0")

from gi.repository import Gtk, Gdk

ROOT = Path.home() / "AxiomOS"
LOGO = ROOT / "assets/branding/axiomos-logo.png"

CSS = """
window {
    background: #080f1c;
    color: #f1f5f9;
}

.brand-title {
    font-size: 30px;
    font-weight: bold;
    color: #5eead4;
}

.subtitle {
    color: #94a3b8;
    font-size: 12px;
}

.section-title {
    color: #e2e8f0;
    font-size: 17px;
    font-weight: bold;
}

.app-card {
    background-image: none;
    background-color: #142238;
    border: 1px solid #30445d;
    border-radius: 14px;
    color: #f1f5f9;
    padding: 15px;
    box-shadow: none;
}

.app-card:hover {
    background-color: #203449;
    border-color: #2dd4bf;
}

.app-card:active {
    background-color: #164e55;
}

.app-name {
    font-size: 12px;
    font-weight: bold;
    color: #f1f5f9;
}

.footer {
    color: #94a3b8;
    font-size: 11px;
}

separator {
    background: #293b52;
}
"""

class AxiomLauncher(Gtk.Window):

    def __init__(self):

        super().__init__(
            title="AxiomOS | Application Centre"
        )

        self.set_default_size(740, 530)
        self.set_position(Gtk.WindowPosition.CENTER)
        self.set_border_width(22)

        if LOGO.exists():
            self.set_icon_from_file(str(LOGO))

        provider = Gtk.CssProvider()
        provider.load_from_data(CSS.encode())

        Gtk.StyleContext.add_provider_for_screen(
            Gdk.Screen.get_default(),
            provider,
            Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION
        )

        main = Gtk.Box(
            orientation=Gtk.Orientation.VERTICAL,
            spacing=15
        )

        self.add(main)

        header = Gtk.Box(spacing=15)

        if LOGO.exists():

            from gi.repository import GdkPixbuf

            pixbuf = GdkPixbuf.Pixbuf.new_from_file_at_scale(
                str(LOGO), 64, 64, True
            )

            header.pack_start(
                Gtk.Image.new_from_pixbuf(pixbuf),
                False, False, 0
            )

        brand = Gtk.Box(
            orientation=Gtk.Orientation.VERTICAL,
            spacing=4
        )

        brand.pack_start(
            self.label("AxiomOS", "brand-title"),
            False, False, 0
        )

        brand.pack_start(
            self.label(
                "APPLICATION CENTRE",
                "subtitle"
            ),
            False, False, 0
        )

        header.pack_start(brand, True, True, 0)

        main.pack_start(header, False, False, 0)

        main.pack_start(
            Gtk.Separator(),
            False, False, 0
        )

        main.pack_start(
            self.label(
                "System Applications",
                "section-title"
            ),
            False, False, 0
        )

        grid = Gtk.Grid()

        grid.set_column_spacing(12)
        grid.set_row_spacing(12)
        grid.set_column_homogeneous(True)
        grid.set_row_homogeneous(True)

        apps = [

            (
                "Dashboard",
                "utilities-system-monitor",
                lambda: self.dashboard("")
            ),

            (
                "Terminal",
                "utilities-terminal",
                lambda: self.launch(
                    ["gnome-terminal"]
                )
            ),

            (
                "Kernel Control",
                "preferences-system",
                lambda: self.terminal(
                    'cd "$HOME/AxiomOS/cli"; ./axiomctl'
                )
            ),

            (
                "Memory Lab",
                "drive-harddisk",
                lambda: self.dashboard(
                    "#axiomMemory"
                )
            ),

            (
                "Security Centre",
                "security-high",
                lambda: self.dashboard(
                    "#axiomSecurity"
                )
            ),

            (
                "Performance",
                "view-statistics-symbolic",
                lambda: self.dashboard(
                    "#benchmarkCentre"
                )
            ),

            (
                "Diagnostics",
                "dialog-information",
                lambda: self.terminal(
                    'python3 "$HOME/AxiomOS/cli/diagnostics.py"'
                )
            ),

            (
                "Project Files",
                "folder",
                lambda: self.launch(
                    ["xdg-open", str(ROOT)]
                )
            ),

            (
                "Live Demo",
                "media-playback-start",
                lambda: self.dashboard(
                    "#axiomDemoCentre"
                )
            )
        ]

        for index, (name, icon, action) in enumerate(apps):

            button = Gtk.Button()

            button.get_style_context().add_class(
                "app-card"
            )

            content = Gtk.Box(
                orientation=Gtk.Orientation.VERTICAL,
                spacing=10
            )

            image = Gtk.Image.new_from_icon_name(
                icon,
                Gtk.IconSize.DIALOG
            )

            if name == "Performance":
                from gi.repository import GdkPixbuf
                pixbuf = GdkPixbuf.Pixbuf.new_from_file_at_scale(
                    str(ROOT / "assets/icons/performance.svg"),
                    36, 36, True
                )
                image.set_from_pixbuf(pixbuf)

            image.set_pixel_size(36)

            content.pack_start(
                image, True, True, 0
            )

            content.pack_start(
                self.label(name, "app-name", 0.5),
                False, False, 0
            )

            button.add(content)

            button.connect(
                "clicked",
                lambda widget, fn=action: fn()
            )

            grid.attach(
                button,
                index % 3,
                index // 3,
                1, 1
            )

        main.pack_start(grid, True, True, 0)

        main.pack_start(
            Gtk.Separator(),
            False, False, 0
        )

        footer = Gtk.Box(spacing=10)

        footer.pack_start(
            self.label(
                platform.release(),
                "footer"
            ),
            True, True, 0
        )

        footer.pack_end(
            self.label("AXIOMOS / GROUP 01", "footer"),
            False, False, 0
        )

        main.pack_start(footer, False, False, 0)

        self.connect("destroy", Gtk.main_quit)

    def label(self, text, style, align=0):

        label = Gtk.Label(label=text)
        label.set_xalign(align)

        label.get_style_context().add_class(style)

        return label

    def launch(self, command):

        try:
            subprocess.Popen(
                command,
                start_new_session=True
            )

        except OSError as error:

            dialog = Gtk.MessageDialog(
                transient_for=self,
                message_type=Gtk.MessageType.ERROR,
                buttons=Gtk.ButtonsType.CLOSE,
                text=str(error)
            )

            dialog.run()
            dialog.destroy()

    def terminal(self, command):

        self.launch([
            "gnome-terminal",
            "--",
            "bash",
            "-c",
            command + "; exec bash"
        ])

    def dashboard(self, section):

        if not section:

            self.launch([
                "bash",
                str(ROOT / "scripts/launch_silent.sh")
            ])

            return

        self.launch([
            "google-chrome-stable",
            "--disable-gpu",
            "--disable-extensions",
            "--no-first-run",
            "--user-data-dir=" +
            str(Path.home() / ".axiomos-browser"),
            "--app=http://127.0.0.1:8080/" + section
        ])

window = AxiomLauncher()
window.show_all()
Gtk.main()
