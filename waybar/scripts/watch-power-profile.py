#!/usr/bin/python3
"""Emit the power profile on D-Bus changes instead of polling a Python CLI."""

from gi.repository import Gio, GLib


def main():
    proxy = Gio.DBusProxy.new_for_bus_sync(
        Gio.BusType.SYSTEM,
        Gio.DBusProxyFlags.DO_NOT_AUTO_START,
        None,
        "net.hadess.PowerProfiles",
        "/net/hadess/PowerProfiles",
        "net.hadess.PowerProfiles",
        None,
    )
    previous = None

    def emit(*_):
        nonlocal previous
        value = proxy.get_cached_property("ActiveProfile")
        profile = value.unpack() if proxy.get_name_owner() and value else "unavailable"
        if profile != previous:
            print(profile, flush=True)
            previous = profile

    proxy.connect("g-properties-changed", emit)
    proxy.connect("notify::g-name-owner", emit)
    emit()
    GLib.MainLoop().run()


if __name__ == "__main__":
    main()
