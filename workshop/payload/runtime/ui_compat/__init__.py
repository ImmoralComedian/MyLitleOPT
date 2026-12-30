from pathlib import Path

def root183(row):
    """Only readers that explicitly support a virtual root may use one.
    Legacy directory-only adapters continue to see an opaque archive."""
    if row.get('zip183') is not None:return row['zip183']
    if row.get('opaque') or not row.get('path'):return None
    return Path(row['path'])
