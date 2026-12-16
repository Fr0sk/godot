def can_build(env, platform):
    return True


def configure(env):
    import scsub_hooks

    scsub_hooks.install(env)
