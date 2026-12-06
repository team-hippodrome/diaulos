"""Platform helpers shared by the replay runners (tools/run_replays.py, tools/evidence/)."""
import json
import os
import subprocess

BACKENDS = {"directx": (1, "DirectX 11"), "opengl": (2, "OpenGL"), "metal": (3, "Metal"), "vulkan": (4, "Vulkan")}


def process_options():
    """subprocess.run keyword arguments: low priority, in its own process group (a timeout ends the whole group)"""
    if os.name == "nt":
        return {"creationflags": subprocess.CREATE_NO_WINDOW | subprocess.IDLE_PRIORITY_CLASS}
    return {"preexec_fn": low_priority, "start_new_session": True}


def low_priority():
    os.setpriority(os.PRIO_PROCESS, 0, max(15, os.getpriority(os.PRIO_PROCESS, 0)))


def backend_home(env, directory, backend=None):
    """SHIP_HOME=directory, with the renderer from `backend` (or PORT_TEST_BACKEND) written to its settings file"""
    backend = backend or env.get("PORT_TEST_BACKEND")
    os.makedirs(directory, exist_ok=True)
    env["SHIP_HOME"] = directory
    if not backend:
        return
    ident, name = BACKENDS[backend]
    config = {"Window": {"Backend": {"Id": ident, "Name": name}}}
    # PORT_TEST_MSAA=<n>: the anti-aliasing setting (Vulkan pipelines are recorded per sample count)
    if env.get("PORT_TEST_MSAA"):
        config["CVars"] = {"gMSAAValue": int(env["PORT_TEST_MSAA"])}
    with open(os.path.join(directory, "diaulos.cfg.json"), "w") as f:
        json.dump(config, f)


def actual_backend(directory):
    try:
        with open(os.path.join(directory, "diaulos.cfg.json")) as f:
            return json.load(f)["Window"]["Backend"]["Id"]
    except (OSError, ValueError, KeyError):
        return None
