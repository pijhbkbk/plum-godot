"""Functions used to generate source files during build time"""

import os

import methods


# See also `scene/theme/icons/default_theme_icons_builders.py`.
def make_editor_icons_action(target, source, env):
    icon_names = []
    svg_literals = []
    medium_thumb_indices = []
    big_thumb_indices = []

    for idx, svg in enumerate(source):
        path = str(svg)
        with open(path, encoding="utf-8", newline="\n") as file:
            svg_literals.append(methods.to_raw_cstring(file.read()))

        name = os.path.splitext(os.path.basename(path))[0]
        icon_names.append(f'"{name}"')

        if name.endswith("MediumThumb"):
            medium_thumb_indices.append(str(idx))
        elif name.endswith(("BigThumb", "GodotFile")):
            big_thumb_indices.append(str(idx))

    names_initializer = ",\n\t".join(icon_names)
    svg_initializer = ",\n\t".join(svg_literals)

    with methods.generated_wrapper(str(target[0])) as file:
        file.write(f"""\
inline constexpr int editor_icons_count = {len(icon_names)};
inline constexpr const char *editor_icons_sources[] = {{
	{svg_initializer}
}};

inline constexpr const char *editor_icons_names[] = {{
	{names_initializer}
}};

inline constexpr int editor_md_thumbs_count = {len(medium_thumb_indices)};
inline constexpr int editor_md_thumbs_indices[] = {{ {", ".join(medium_thumb_indices)} }};

inline constexpr int editor_bg_thumbs_count = {len(big_thumb_indices)};
inline constexpr int editor_bg_thumbs_indices[] = {{ {", ".join(big_thumb_indices)} }};
""")
