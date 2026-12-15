"""psyco stand-in for the 64-bit EventScripts build.

psyco, the JIT that EventScripts 2.1.1 shipped for Python 2.5, only exists for 32-bit x86. The libraries of
EventScripts and many addons call psyco.full() at import time without a fallback, so this module keeps those
calls working and does nothing: the code simply runs in the regular Python interpreter.
"""
__version__ = 0x010600f0
version_info = (1, 6, 0, 'final', 0)


def _noop(*args, **kwargs):
    return None


full = profile = background = log = runonly = stop = cannotcompile = unbind = unproxy = _noop


def bind(x, *args, **kwargs):
    return x


def proxy(x, *args, **kwargs):
    return x


class error(Exception):
    pass


class warning(Warning):
    pass
