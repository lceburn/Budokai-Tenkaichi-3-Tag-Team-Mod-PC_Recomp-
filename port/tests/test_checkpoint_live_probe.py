import struct,unittest,tempfile
from pathlib import Path
from unittest.mock import patch
from tag_checkpoint_archive import checksum
from tag_checkpoint_concurrent import read_live

def fixture():
    p=bytearray(128);p[:8]=b'TCLIVE01';struct.pack_into('<II',p,8,128,3)
    struct.pack_into('<13Q',p,16,1,2,3,4,5,400,6,7,401,800,808,10000,1000)
    struct.pack_into('<Q',p,120,checksum(p[:120]));return p
class LiveProbeAuditTests(unittest.TestCase):
    def test_valid_marker_and_nonce(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'live';p.write_bytes(fixture());self.assertEqual(read_live(p,'6')['head'],800);self.assertIsNone(read_live(p,'7'))
    def test_partial_and_correct_checksum_invalid_windows(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'live'
            for at,value,fmt in [(12,0,'I'),(12,1024,'I'),(16,0,'Q'),(72,0,'Q'),(80,399,'Q'),(88,1002,'Q'),(96,799,'Q')]:
                data=fixture();struct.pack_into('<'+fmt,data,at,value);struct.pack_into('<Q',data,120,checksum(data[:120]));p.write_bytes(data);self.assertIsNone(read_live(p,'6'))
            p.write_bytes(fixture()[:-1]);self.assertIsNone(read_live(p,'6'))
    def test_transient_windows_sharing_and_missing_file_retry(self):
        for failure in (PermissionError('sharing'),FileNotFoundError('replacement')):
            with patch.object(Path,'read_bytes',side_effect=failure):self.assertIsNone(read_live(Path('probe'),'6'))
if __name__=='__main__':unittest.main()
