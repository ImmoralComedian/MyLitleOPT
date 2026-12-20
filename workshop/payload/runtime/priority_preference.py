"""One startup read; user declines survive updates until the next manual Install."""
import hashlib,json,os,uuid
from pathlib import Path

class Preference:
    def __init__(self,game):
        self.game=str(Path(game).resolve()).casefold()
        receipt=Path(game).parent/'MyLitleOPT/install-state.json'
        state=json.loads(receipt.read_text('utf-8-sig')) if receipt.exists() else {}
        preference=state.get('priority_preference')
        self.generation='legacy'
        self.enabled=True
        if preference is not None:
            generation=preference['generation']
            if (preference.get('schema')!=1 or type(preference.get('enabled')) is not bool or
                not isinstance(generation,str) or len(generation)!=32 or uuid.UUID(generation).hex!=generation):
                raise ValueError('Install.cmd: invalid priority preference')
            self.generation=generation
            self.enabled=preference['enabled']
        root=Path(os.environ['LOCALAPPDATA'])/'MyLitleOPT/priority'
        self.path=root/(hashlib.sha256(self.game.encode('utf-8')).hexdigest()+'.json')
        if self.enabled and self.path.exists():
            # A damaged optional preference is replaced by the next manual decision.
            try:
                if self.path.stat().st_size>4096:raise ValueError('Oversized preference')
                saved=json.loads(self.path.read_text('utf-8'))
                if saved==self.record():self.enabled=False
            except (OSError,ValueError):pass

    def record(self):
        return dict(schema=1,game=self.game,generation=self.generation,declined=True)

    def decline(self):
        self.enabled=False
        self.path.parent.mkdir(parents=True,exist_ok=True)
        temp=self.path.with_name('.'+uuid.uuid4().hex+'.tmp')
        try:
            with temp.open('x',encoding='utf-8') as f:
                json.dump(self.record(),f);f.flush();os.fsync(f.fileno())
            temp.replace(self.path)
        finally:
            if temp.exists():temp.unlink()
