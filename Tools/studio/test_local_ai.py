"""No downloads, credentials, UE session, or GPU required."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import MagicMock, patch

import numpy as np
import soundfile as sf
import fetch_public as weights
from local_ai import audio


class LocalTests(unittest.TestCase):
    def test_sound(self):
        with tempfile.TemporaryDirectory() as folder:
            wav = Path(folder)/"test.wav"
            tone = np.sin(np.arange(24000)*0.1)
            audio(np.stack([tone, tone]), 24000, wav)
            info = sf.info(wav)
            self.assertEqual((info.frames,info.channels,info.samplerate,info.subtype),
                             (48000,1,48000,"PCM_16"))
            with self.assertRaises(ValueError):
                audio(np.zeros(512), 48000, wav)

    def test_token_and_ranges(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(weights.requests,"get") as get:
            path = Path(folder)/"part"
            path.touch()
            response = MagicMock()
            get.return_value.__enter__.return_value = response
            response.content = b"data"
            weights.fetch("https://example.invalid",path,0,3,4,"test")
            self.assertEqual(path.read_bytes(),b"data")
            self.assertNotIn("Range",get.call_args.kwargs["headers"])
            with patch.object(weights,"chunk",4):
                response.headers = {"Content-Range":"bytes 4-7/8"}
                weights.fetch("https://example.invalid",path,4,7,8,"test")
                self.assertEqual(path.read_bytes(),b"datadata")
                self.assertEqual(get.call_args.kwargs["headers"]["Range"],"bytes=4-7")


if __name__ == "__main__":
    unittest.main()
