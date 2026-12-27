"""Functions used to generate source files during build time"""

import os

import methods


# See also `editor/icons/editor_icons_builders.py`.
def make_default_theme_icons_action(target, source, env):
    icon_names = []
    svg_literals = []

    for src in map(str, source):
        with open(src, encoding="utf-8", newline="\n") as file:
            svg_literals.append(methods.to_raw_cstring(file.read()))

        name = os.path.splitext(os.path.basename(src))[0]
        icon_names.append(f'"{name}"')

    names_initializer = ",\n\t".join(icon_names)
    svg_initializer = ",\n\t".join(svg_literals)

    with methods.generated_wrapper(str(target[0])) as file:
        file.write(f"""\
inline constexpr int default_theme_icons_count = {len(icon_names)};
inline constexpr const char *default_theme_icons_sources[] = {{
	{svg_initializer}
}};

inline constexpr const char *default_theme_icons_names[] = {{
	{names_initializer}
}};
""")
