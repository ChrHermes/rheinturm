import unittest
import zlib
from wifi import encode

SAMPLE = """PRIMARY_WIFI_SSID="First net"
PRIMARY_WIFI_PASS='abc#=123'
SECONDARY_WIFI_SSID=Second
SECONDARY_WIFI_PASS=12345678"""


class WifiTest(unittest.TestCase):
    def test_partition(self):
        data = encode(SAMPLE)
        self.assertEqual(len(data), 200)
        self.assertTrue(data.startswith(b"RTW1First net\0"))
        self.assertEqual(data[36:45], b"abc#=123\0")
        self.assertEqual(data[100:107], b"Second\0")
        self.assertEqual(int.from_bytes(data[-4:], "little"), zlib.crc32(data[:-4]))

    def test_invalid(self):
        for value in ("", "short", "x" * 64, "abc\0defgh"):
            with self.assertRaises(ValueError):
                encode(SAMPLE.replace("12345678", value))


if __name__ == "__main__":
    unittest.main()
