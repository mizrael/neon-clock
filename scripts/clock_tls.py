from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess
import tarfile

Import("env")

platform = env.PioPlatform()
sdk = Path(platform.get_package_dir("framework-arduinoespressif32-esp32s3-libs"))
tools = Path(platform.get_package_dir("toolchain-xtensa-esp-elf")) / "bin"
prefix = str(tools / "xtensa-esp32s3-elf-")
project = Path(env.subst("$PROJECT_DIR"))
downloads = project / ".pio/clock-tls"
cache = downloads / "sdk"
idf = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
tls = "7a40aa86cb66a1cfff0bddd22b9cce5378c69ffc"
components = cache / f"esp-idf-{idf}/components"
mbed = components / "mbedtls/mbedtls"
config = sdk / "qio_opi/include/sdkconfig.h"
archives = [sdk / f"lib/lib{name}.a" for name in ("mbedtls", "mbedtls_2", "mbedx509", "tfpsacrypto", "esp-tls")]


def extract(repo, revision, digest, paths):
    archive = downloads / (repo + ".tar.gz")
    if not archive.is_file() or sha256(archive.read_bytes()).hexdigest() != digest:
        url = f"https://codeload.github.com/espressif/{repo}/tar.gz/{revision}"
        partial = archive.with_suffix(".part")
        subprocess.run(["curl", "-fsSL", "-o", partial, url], check=True)
        if sha256(partial.read_bytes()).hexdigest() != digest:
            partial.unlink()
            raise RuntimeError(f"Unexpected {repo} source archive for {revision}")
        partial.replace(archive)
    with tarfile.open(archive) as source:
        source.extractall(cache, members=(m for m in source if m.name.startswith(paths)), filter="data")


def prepare():
    if "esp-idf: v6.1.1 051e4c4eb20" not in (sdk / "versions.txt").read_text():
        raise RuntimeError("Clock TLS backport requires the Arduino 4.0.0 ESP32-S3 SDK")
    if cache.exists():
        shutil.rmtree(cache)
    cache.mkdir(parents=True)
    extract("esp-idf", idf, "7dc792ccde7149643dc2a0e852de07416b71df2a8d2faadcad8c046d24426511",
            tuple(f"esp-idf-{idf}/components/{name}/" for name in ("mbedtls", "esp-tls")))
    extract("mbedtls", tls, "6f4d5dda700e526d0a05f2fccc5a09e112bae5c97a930cdef6a8043ac859e57f",
            f"mbedtls-{tls}/")
    (cache / f"mbedtls-{tls}").replace(mbed)
    original = config.read_text()
    setting = "#define CONFIG_MBEDTLS_AES_ROM_TABLES 1\n"
    if original.count(setting) != 1:
        raise RuntimeError("Unexpected S3 AES configuration")
    (cache / "sdkconfig.h").write_text(original.replace(setting, ""))


def sources(archive):
    debug = subprocess.check_output([prefix + "readelf", "-wi", archive])
    paths = re.findall(rb"DW_AT_name[^\n]+?\.\./esp-idf/components/([^\n ]+\.c)\n", debug)
    files = [components / path.decode() for path in paths]
    members = subprocess.check_output([prefix + "ar", "t", archive], text=True).splitlines()
    if [p.name + ".obj" for p in files] != [m for m in members if m.endswith(".c.obj")]:
        raise RuntimeError(f"Cannot match SDK sources for {archive}")
    return [p for p in files if p.name not in ("psa_crypto_mldsa.c", "wrap_mldsa_native.c")]


def fingerprint():
    inputs = [project / "scripts/clock_tls.py", tools.parent / "package.json", sdk / "versions.txt", config,
              sdk / "flags/c_flags", sdk / "flags/defines", sdk / "flags/includes", *archives]
    outputs = [cache / "sdkconfig.h", *(cache / a.name for a in archives), *sorted(components.rglob("*.h"))]
    digest = sha256()
    for path in inputs + outputs:
        if not path.is_file():
            return None
        digest.update(str(path).encode())
        digest.update(sha256(path.read_bytes()).digest())
    return digest.hexdigest()

includes = [cache]
for relative in (sdk / "flags/includes").read_text().split():
    if relative.startswith(("mbedtls/", "esp-tls")) and "pqcp" not in relative:
        includes.append(components / relative)
flags = [f"-I{path}" for path in includes]
env.Prepend(CCFLAGS=flags, LIBPATH=[str(cache)])

private = ["esp-tls/private_include", "mbedtls/port/sha/core/include", "mbedtls/port/aes/dma/include",
           "mbedtls/port/aes/include", "mbedtls/port/include/aes"]
private.extend("mbedtls/mbedtls/tf-psa-crypto/" + path for path in ("dispatch", "platform", "utilities", "drivers/p256-m"))
cc = [prefix + "gcc", "-Os", "@" + str(sdk / "flags/c_flags"), "@" + str(sdk / "flags/defines"),
      *flags, *(f"-I{components / path}" for path in private), "-iprefix", str(sdk / "include") + "/",
      "@" + str(sdk / "flags/includes")]

stamp = cache / "fingerprint"
if not stamp.is_file() or stamp.read_text() != fingerprint():
    prepare()
    for stock in archives:
        objects = []
        for src in sources(stock):
            obj = cache / (src.name + ".obj")
            subprocess.run([*cc, "-c", src, "-o", obj], check=True)
            objects.append(obj)
        if stock.name == "libmbedtls.a":
            bundle = cache / "x509_crt_bundle.S.obj"
            subprocess.run([prefix + "ar", "x", stock, bundle.name], cwd=cache, check=True)
            objects.append(bundle)
        subprocess.run([prefix + "ar", "rcsD", cache / stock.name, *objects], check=True)
    stamp.write_text(fingerprint())
