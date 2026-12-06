Import("env")

import csv
import os
import subprocess

PROJECT_DIR = env.subst("$PROJECT_DIR")
BUILD_DIR = env.subst("$BUILD_DIR")
PARTITIONS_OPTION = env.GetProjectOption("board_build.partitions")
PARTITIONS_FILE = os.path.abspath(
    os.path.join(PROJECT_DIR, PARTITIONS_OPTION or "partitions.csv")
)
DATA_DIR = env.subst("$PROJECT_DATA_DIR")

PARTITION_NAME = "web"

def parse_value(value):
    value = value.strip().lower()

    if value.startswith("0x"):
        return int(value, 16)

    if value.endswith("k"):
        return int(value[:-1]) * 1024

    if value.endswith("m"):
        return int(value[:-1]) * 1024 * 1024

    return int(value)


def find_partition(name):
    with open(PARTITIONS_FILE, "r", encoding="utf-8") as f:
        reader = csv.reader(f)

        for row in reader:
            if not row:
                continue

            label = row[0].strip()

            if not label or label.startswith("#"):
                continue

            if label != name:
                continue

            if len(row) < 5:
                raise RuntimeError(
                    f"Invalid partition definition for '{name}'"
                )

            offset = row[3].strip()
            size = row[4].strip()

            if not offset:
                raise RuntimeError(
                    f"Partition '{name}' requires an explicit offset"
                )

            if not size:
                raise RuntimeError(
                    f"Partition '{name}' requires an explicit size"
                )

            return {
                "offset": parse_value(offset),
                "size": parse_value(size)
            }

    raise RuntimeError(
        f"Partition '{name}' not found in {PARTITIONS_FILE}"
    )


def upload_web(source, target, env):
    partition = find_partition(PARTITION_NAME)

    image = os.path.join(BUILD_DIR, "littlefs.bin")
    filesystem_tool = env.subst("$MKFSTOOL")

    if not filesystem_tool:
        raise RuntimeError("PlatformIO filesystem tool not available")

    subprocess.check_call([
        filesystem_tool,
        "-c", DATA_DIR,
        "-s", str(partition["size"]),
        "-p", "256",
        "-b", "4096",
        image
    ], cwd=PROJECT_DIR)

    image_size = os.path.getsize(image)

    if image_size > partition["size"]:
        raise RuntimeError(
            f"LittleFS image ({image_size} bytes) exceeds "
            f"partition '{PARTITION_NAME}' ({partition['size']} bytes)"
        )

    offset = "0x{:X}".format(partition["offset"])

    print()
    print("========================================")
    print(" pmgHub WEB upload")
    print("========================================")
    print(f"Partition : {PARTITION_NAME}")
    print(f"Offset    : {offset}")
    print(f"Size      : {partition['size']} bytes")
    print(f"Image size: {image_size} bytes")
    print(f"Image     : {image}")
    print("========================================")
    print()

    uploader = env.subst("$UPLOADER")

    if not uploader:
        raise RuntimeError("PlatformIO esptool uploader not available")

    if (
        os.name == "nt"
        and not os.path.isfile(uploader)
        and os.path.isfile(uploader + ".exe")
    ):
        uploader += ".exe"

    if not os.path.isfile(uploader):
        raise RuntimeError(f"esptool uploader not found: {uploader}")

    command = [uploader]
    if uploader.lower().endswith(".py"):
        python = env.subst("$PYTHONEXE")
        if not python:
            raise RuntimeError("PlatformIO Python executable not available")
        command.insert(0, python)

    upload_port = env.subst("$UPLOAD_PORT")
    upload_speed = env.subst("$UPLOAD_SPEED")

    subprocess.check_call(command + [
        "--chip", "esp32s3",
        "--port", upload_port,
        "--baud", upload_speed,
        "--before", "default_reset",
        "--after", "hard_reset",
        "write_flash",
        offset,
        image
    ])


env.AddCustomTarget(
    name="uploadweb",
    dependencies=[],
    actions=upload_web,
    title="Upload Web",
    description="Build and upload pmgHub WEB LittleFS partition"
)