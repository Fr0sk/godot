def can_build(env, platform):
    # ledge_gdscript_patch is optional: without it there are no get_from()/
    # get_all_from() methods, but find()/find_all() keep working.
    env.module_add_dependencies("ledge_component_system", ["ledge_gdscript_patch"], True)
    return True


def configure(env):
    pass


def get_doc_classes():
    return [
        "Component",
    ]


def get_doc_path():
    return "doc_classes"
