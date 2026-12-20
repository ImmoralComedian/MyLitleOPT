"""Startup prefilter. The native host DLC mask remains the final authority."""
import json

DLC_COMPONENTS = {
    'psionic_ui': ('dlc/dlc037_shadows_shroud/dlc037.dlc', 'dlc/dlc037_shadows_shroud/dlc037.zip'),
    'exhibit_rule': ('dlc/dlc034_grand_archive/dlc034.dlc', 'dlc/dlc034_grand_archive/dlc034.zip'),
    'archive_ui': ('dlc/dlc034_grand_archive/dlc034.dlc', 'dlc/dlc034_grand_archive/dlc034.zip'),
    'vivarium_ui': ('dlc/dlc034_grand_archive/dlc034.dlc', 'dlc/dlc034_grand_archive/dlc034.zip'),
    'biogenesis_growth': ('dlc/dlc036_biogenesis/dlc036.dlc', 'dlc/dlc036_biogenesis/dlc036.zip'),
    'fauna_schedule': ('dlc/dlc034_grand_archive/dlc034.dlc', 'dlc/dlc034_grand_archive/dlc034.zip'),
    'relay_network': ('dlc/dlc027_overlord/dlc027.dlc', 'dlc/dlc027_overlord/dlc027.zip'),
    'relay_budget': ('dlc/dlc027_overlord/dlc027.dlc', 'dlc/dlc027_overlord/dlc027.zip'),
    'aura_schedule': ('dlc/dlc037_shadows_shroud/dlc037.dlc', 'dlc/dlc037_shadows_shroud/dlc037.zip'),
    'storm_schedule': ('dlc/dlc033_cosmic_storms/dlc033.dlc', 'dlc/dlc033_cosmic_storms/dlc033.zip'),
}


def select_components(scripts, exe, profile):
    config = json.loads((profile/'dlc_load.json').read_text(encoding='utf-8-sig'))
    disabled = {str(value).replace('\\', '/').casefold() for value in config.get('disabled_dlcs', [])}
    selected = []
    for name, source in scripts:
        content = DLC_COMPONENTS.get(name)
        if content and (content[0] in disabled or not all((exe.parent/path).is_file() for path in content)):
            continue
        selected.append((name, source))
    return selected
