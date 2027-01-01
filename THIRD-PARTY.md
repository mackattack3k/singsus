# Third-party parts

Singsus is under the GPL 3.0 (`LICENSE`), as it contains parts of Android Auto+. They came here through [Senstream](https://github.com/mackattack3k/senstream).

| Part | From | Licence |
|---|---|---|
| `src/log.c`, `src/args.h`, `src/qt_min.h`, `src/qt.imports`, `src/util.*`, `ihu/` but `ihu/openihu/`, `tools/deploy-vbf.py`, `tools/lzss.c` | [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus) (aaayd), changed and trimmed | GPL 3.0 |
| `src/shell.cpp`, `src/main.cpp` | after the same parts of Android Auto+ and aaayd's other apps; the HMI sequence follows sls13n's [sensus-sdk](https://github.com/sls13n/sensus-sdk) | here GPL 3.0 |
| `ihu/thread.*` | aaayd's Plex app for the Sensus, which has them from Android Auto+ | GPL 3.0 |
| `ihu/openihu/` | [OpenIHU](https://github.com/x119/OpenIHU) (X119) | MIT, see `ihu/openihu/LICENSE` |
| `src/http.*`, `src/json.c`, `src/os.*`, `src/share.h`, `tests/host_os.c` | [Senstream](https://github.com/mackattack3k/senstream) | GPL 3.0 |
| `src/firewall.c`, `src/permit*`, `src/car.c` | Android Auto+ (aaayd), through Senstream | GPL 3.0 |
| `third_party/bearssl/` | [BearSSL](https://www.bearssl.org/) (Thomas Pornin) | MIT, see `third_party/bearssl/LICENSE.txt` |
| `content/cacert.pem` | Mozilla's list of certificate authorities, as [certifi](https://github.com/certifi/python-certifi) has it | MPL 2.0 |
| `.github/workflows/`, `tools/release.py`, `tools/version.py`, `tests/release_test.py`, `AGENTS.md` | Senstream | GPL 3.0 |
