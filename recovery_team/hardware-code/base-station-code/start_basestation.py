#!/usr/bin/env python3
"""
N4 Base Station Startup Script
Starts all required services for the base station and ensures ports are free.
"""

import subprocess
import sys
import os
import time
import shutil

PROC_GROUP = []

PORTS = {
    "tiles": 8080,
    "vite": 5173,
    "mqtt": 1883,
    "api": 3000,
}
DEFAULT_MAP_DIRECTORY = os.path.join(os.path.expanduser("~"), "Documents", "maps")
MBTILES_FILENAME = os.environ.get("N4_MAP_FILE", "kenya.mbtiles")

def resolve_mbtiles_path():
    """Resolve an MBTiles file from environment settings or interactive setup."""
    map_directory = os.environ.get("N4_MAP_DIR", "").strip()
    if map_directory:
        map_directory = os.path.abspath(os.path.expanduser(map_directory))
    else:
        map_directory = DEFAULT_MAP_DIRECTORY
        if sys.stdin.isatty():
            entered_directory = input(
                f"Enter map directory [{map_directory}]: "
            ).strip()
            if entered_directory:
                map_directory = os.path.abspath(os.path.expanduser(entered_directory))

    explicit_path = os.path.abspath(os.path.expanduser(MBTILES_FILENAME))
    if os.path.isabs(MBTILES_FILENAME) and os.path.isfile(explicit_path):
        return explicit_path

    candidate = os.path.join(map_directory, MBTILES_FILENAME)
    if os.path.isfile(candidate):
        return candidate

    if os.path.isdir(map_directory) and sys.stdin.isatty():
        mbtiles_files = sorted(
            entry for entry in os.listdir(map_directory)
            if entry.lower().endswith(".mbtiles")
        )
        if mbtiles_files:
            entered_name = input(
                "Enter the MBTiles filename [{}]: ".format(
                    mbtiles_files[0] if len(mbtiles_files) == 1 else ", ".join(mbtiles_files)
                )
            ).strip()
            if entered_name:
                candidate = os.path.join(map_directory, entered_name)
                if os.path.isfile(candidate):
                    return candidate

    return candidate
def kill_on_port(port: int):
    """Kill any processes listening on the given TCP port (Windows)."""
    if os.name != "nt":
        return
    try:
        # Use netstat to find PIDs, then force kill each PID
        cmd = f"netstat -ano | findstr :{port}"
        res = subprocess.run(cmd, shell=True, capture_output=True, text=True)
        if res.returncode == 0 and res.stdout:
            lines = [ln.strip() for ln in res.stdout.strip().splitlines() if ln.strip()]
            pids = set()
            for ln in lines:
                parts = ln.split()
                if len(parts) >= 5 and 'LISTENING' in ln:
                    pid = parts[-1]
                    if pid.isdigit():
                        pids.add(pid)
            for pid in pids:
                try:
                    print(f"🔪 Killing PID {pid} on port {port}…")
                    subprocess.run(f"taskkill /PID {pid} /F", shell=True, capture_output=True)
                except Exception:
                    pass
    except Exception:
        pass

def _spawn(name, cmd, cwd=None):
    """Spawn a child process and store it for cleanup."""
    print(f"▶ Starting {name}: {' '.join(cmd) if isinstance(cmd, list) else cmd}")
    kwargs = {
        "shell": os.name == "nt",
        "cwd": cwd or os.getcwd(),
        "stdout": None,
        "stderr": None,
    }
    if os.name == "nt":
        kwargs["creationflags"] = subprocess.CREATE_NEW_PROCESS_GROUP
    p = subprocess.Popen(cmd, **kwargs)
    PROC_GROUP.append((name, p))
    return p

def _cleanup():
    """Terminate all spawned processes."""
    print("\n🧹 Cleaning up child processes...")
    for name, p in PROC_GROUP:
        try:
            if p.poll() is None:
                print(f"⏹ Stopping {name}...")
                p.terminate()
                try:
                    p.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    print(f"⚠ Forcing kill of {name}...")
                    p.kill()
        except Exception:
            pass

def _ensure_npm_deps():
    """Install npm dependencies if missing (checks for node_modules/sql.js)."""
    try:
        need_install = False
        nm = os.path.join(os.getcwd(), 'node_modules')
        sqljs = os.path.join(nm, 'sql.js')
        if not os.path.isdir(nm) or not os.path.isdir(sqljs):
            need_install = True
        if need_install:
            print("📦 Installing npm dependencies (one-time)...")
            lockfile = os.path.join(os.getcwd(), 'package-lock.json')
            if os.path.exists(lockfile):
                    if os.name == "nt":
                        subprocess.run(["cmd", "/c", "npm", "install"], check=False)
                    else:
                        subprocess.run(["npm", "install"], check=False)
            else:
                if os.name == "nt":
                    subprocess.run(["cmd", "/c", "npm", "install", "--no-fund", "--no-audit"], check=False)
                else:
                    subprocess.run(["npm", "install", "--no-fund", "--no-audit"], check=False)
        else:
            print("📦 npm dependencies present")
    except Exception:
        # Don't fail startup if install check fails; we'll let runtime errors surface
        pass

def start_basestation():
    """Start the base station with all services"""
    print("🚀 Starting N4 Base Station...")
    print()
    print("This will start:")
    print("- Python server with auto USB reconnection")
    print("- npm dev server (React app)")
    print("- Tileserver for maps")
    print("- Mosquitto MQTT broker")
    print()
    print("Press Ctrl+C to stop all services")
    print()
    
    try:
        # Change to the script directory
        os.chdir(os.path.dirname(os.path.abspath(__file__)))
        mbtiles_path = resolve_mbtiles_path()
        print(f"ℹ️ Checking for MBTiles file at: {mbtiles_path}")

        # Ensure ports are free
        print("🔧 Ensuring required ports are free…")
        for label, prt in PORTS.items():
            kill_on_port(prt)
        time.sleep(1)

        # Ensure npm deps before starting JS processes
        _ensure_npm_deps()

        # 1) Mosquitto (matches guide: mosquitto -c mosquitto.conf)
        if os.name == "nt":
            _spawn("mosquitto", ["cmd", "/c", "mosquitto", "-c", "mosquitto.conf"])
        else:
            _spawn("mosquitto", ["mosquitto", "-c", "mosquitto.conf"])

        # 2) TileServer-GL - Use the absolute file path directly
        if not os.path.exists(mbtiles_path):
            print(f"❌ ERROR: MBTiles file NOT FOUND at {mbtiles_path}.")
            print("Set N4_MAP_DIR and optionally N4_MAP_FILE, or enter the directory at setup.")
            sys.exit(1) # Exit if the required map file isn't there
        else:
            print(f"✅ MBTiles file found.")
        tile_server_command = [
            "tileserver-gl",
            "--file",
            mbtiles_path,
            "--port",
            "8080",
        ]
        if os.name == "nt":
            if shutil.which("tileserver-gl"):
                _spawn("tileserver-gl", ["cmd", "/c", *tile_server_command])
            else:
                _spawn("tileserver-gl(npx)", ["cmd", "/c", "npx", "--yes", *tile_server_command])
        else:
            if shutil.which("tileserver-gl"):
                _spawn("tileserver-gl", tile_server_command)
            else:
                _spawn("tileserver-gl(npx)", ["npx", "--yes", *tile_server_command])
        # ...
                # 3) Frontend Vite (no concurrently)
        if os.name == "nt":
            _spawn("vite", ["cmd", "/c", "npm", "run", "dev:client"])
        else:
            _spawn("vite", ["npm", "run", "dev:client"])

        # 4) Node API server
        if os.name == "nt":
            _spawn("node api", ["cmd", "/c", "node", "server.js"])
        else:
            _spawn("node api", ["node", "server.js"])

        # 5) Python telemetry server runs in main process
        print("▶ Starting integrated telemetry server...")
        
        # Import and run the integrated server.
        # Preferred module path is research/scripts/server.py.
        import threading
        try:
            from research.scripts.server import (
                setup_csv_logging, setup_mqtt_connection, start_usb_monitor,
                open_serial, start_simulation, main_loop, command_interface,
                SIMULATION_MODE,
            )
        except ModuleNotFoundError:
            # Backward-compat fallback for older layouts.
            from research.server import (
                setup_csv_logging, setup_mqtt_connection, start_usb_monitor,
                open_serial, start_simulation, main_loop, command_interface,
                SIMULATION_MODE,
            )
        
        # Setup CSV logging
        setup_csv_logging()
        
        # Setup MQTT connection
        setup_mqtt_connection()
        
        # Start USB monitoring
        start_usb_monitor()
        
        # Simulation vs real serial
        if SIMULATION_MODE:
            print("SIMULATION_MODE=1: skipping serial open and starting simulator")
            start_simulation()
        else:
            open_serial()
        
        # Start main loop in background
        loop_thread = threading.Thread(target=main_loop, daemon=True)
        loop_thread.start()
        
        print("✅ Telemetry server running")
        
        # Keep main process alive
        while True:
            time.sleep(1)

    except KeyboardInterrupt:
        print("\n🛑 Shutting down base station...")
    except Exception as e:
        print(f"❌ Error starting base station: {e}")
    finally:
        _cleanup()
        print("👋 Base station stopped.")

if __name__ == "__main__":
    start_basestation()
