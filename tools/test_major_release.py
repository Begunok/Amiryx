import copy
import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from check_major_release import check


class MajorReleaseTests(unittest.TestCase):
    def test_legacy_release_keeps_existing_gate(self):check('1.3.1',{},Path('.'))

    def test_missing_open_or_unproven_features_cannot_release(self):
        for features in [[],[dict(id='P1-A',status='open')],[dict(id='P2-A',status='fixed')]]:
            with self.subTest(features=features),self.assertRaises(ValueError):check('1.4.0',dict(target_version='1.4.0',items=features),Path('.'))

    def test_evidence_paths_and_target_match(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'test.cpp').touch();(root/'validation.md').touch()
            register=dict(target_version='1.4.0',items=[dict(id='P1-A',status='fixed',evidence=dict(tests=['test.cpp'],validation='validation.md'))])
            check('1.4.0',register,root) # Synthetic fixture; not engine acceptance.
            for bad in ['missing.cpp','../outside.cpp']:
                copy_register=copy.deepcopy(register);copy_register['items'][0]['evidence']['tests']=[bad]
                with self.assertRaises(ValueError):check('1.4.0',copy_register,root)
            with self.assertRaises(ValueError):check('1.4.1',register,root)
            register['items']*=2
            with self.assertRaises(ValueError):check('1.4.0',register,root)


    def test_scoped_release_retains_the_original_roadmap_and_all_checks(self):
        root=Path(__file__).resolve().parents[1]
        data=root/'docs'/'validation'
        roadmap=(data/'major-update-roadmap.json').read_bytes()
        self.assertEqual(hashlib.sha256(roadmap).hexdigest(),
                         'e641dbc859f72560b790768d0a27764d630c53f05e398d61e30d9c678d3bee7e')
        original=json.loads(roadmap)
        features=[item for item in original['items'] if item['id'].startswith(('P1-', 'P2-'))]
        self.assertEqual(len(features),42)
        self.assertEqual([item['id'] for item in features if item['status']=='fixed'],['P1-ANIM-04'])
        register=json.loads((data/'major-update-register.json').read_bytes())
        expected={'P1-140-PROJECTS','P1-140-EDITING','P1-140-PACKAGES',
                  'P1-ANIM-04','P2-140-FIND','P2-140-TEMPLATES','P2-140-THEMES'}
        self.assertEqual({item['id'] for item in register['items']},expected)
        self.assertEqual(len(register['items']),len(expected))
        self.assertEqual(register['roadmap_archive'],'docs/validation/major-update-roadmap.json')
        for item in register['items']:
            with self.subTest(id=item['id']):
                # Isolate each real scope item to prove it is gated, even before
                # another current item finishes native verification.
                scoped=dict(register,items=[copy.deepcopy(item)])
                scoped['items'][0]['status']='partial'
                with self.assertRaisesRegex(ValueError,item['id']):
                    check('1.4.0',scoped,root)
                scoped['items'][0]['status']='fixed'
                check('1.4.0',scoped,root)
                scoped['items'][0]['evidence']['tests']=['__missing_release_evidence__']
                with self.assertRaisesRegex(ValueError,item['id']):
                    check('1.4.0',scoped,root)


if __name__=='__main__':unittest.main()
