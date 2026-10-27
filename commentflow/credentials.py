"""Only encrypted operating-system credential stores are accepted."""

import sys

import keyring


def ensure_secure_backend():
    if sys.platform == "win32":
        from keyring.backends.Windows import WinVaultKeyring

        backend = WinVaultKeyring()
    elif sys.platform == "darwin":
        from keyring.backends.macOS import Keyring

        backend = Keyring()
    else:
        from keyring.backends.SecretService import Keyring

        backend = Keyring()
    # Accessing priority verifies availability (e.g. a running Secret Service).
    if backend.priority <= 0:
        raise RuntimeError("Защищённое системное хранилище недоступно")
    keyring.set_keyring(backend)
