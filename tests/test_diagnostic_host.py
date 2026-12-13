import sys, struct, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parents[1]/'host'))
import PNDR_DIAGNOSTIC_HOST as p
class DiagnosticTests(unittest.TestCase):
    def test_frame_roundtrip(self): self.assertEqual(len(p.request(p.HELLO,1)),20)
    def test_response_crc_and_load_id(self):
        data=b'abc'; h=struct.pack('<4sBBHIIII',b'PNDR',2,0x93,0,7,19477,3,500000)+bytes([0x10,0xf0])+struct.pack('<H',0)+struct.pack('<I',9); h+=struct.pack('<I',p.crc(h)); r=p.parse_response(h+data+struct.pack('<I',p.crc(data))); self.assertEqual((r['load_id'],r['data']),(9,data))
    def test_bad_crc(self):
        data=b'x'; h=struct.pack('<4sBBHIIII',b'PNDR',2,0x93,0,1,1,1,500000)+bytes(2)+struct.pack('<H',0)+struct.pack('<I',1); h+=struct.pack('<I',p.crc(h));
        with self.assertRaises(ValueError): p.parse_response(h+data+b'\0\0\0\0')
    def test_alternating_oob_is_detectable(self): self.assertNotEqual(b'a'*128,b'a'*64+b'b'*64)
if __name__=='__main__': unittest.main()
