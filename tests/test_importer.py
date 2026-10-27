import pytest

from commentflow.importer import ImportError, import_csv, import_file, import_text, import_url, normalize_url


def test_tiktok_stable_identity_across_user_and_tracking():
    first = import_url("https://m.tiktok.com/@first/video/123456789?utm_source=x#fragment")
    second = import_url("https://www.tiktok.com/@other/video/123456789/")
    assert first.source_key == second.source_key
    assert first.url == "https://www.tiktok.com/@first/video/123456789/"
    assert first.context == ""


def test_instagram_canonical_reels_and_post_id():
    canonical, platform, key = normalize_url("https://instagram.com/reels/Abcd123/?igsh=tracking")
    assert canonical == "https://www.instagram.com/reel/Abcd123/"
    assert platform == "Instagram"
    assert key == import_url("https://www.instagram.com/p/Abcd123").source_key


@pytest.mark.parametrize(
    "url",
    [
        "http://www.tiktok.com/@name/video/1234567",
        "https://www.tiktok.com.evil.test/@name/video/1234567",
        "https://user:password@www.instagram.com/reel/ABC",
        "https://instagram.com:9999/reel/ABC",
        "https://instagram.com/name/",
        "https://tiktok.com/@name/",
        "file:///tmp/test.mp4",
        "https://www.instagram.com/reel/ABC\n",
    ],
)
def test_invalid_urls(url):
    # Surrounding whitespace is accepted; embedded newline is not.
    if url.endswith("\n"):
        url = url.replace("ABC\n", "AB\nC")
    with pytest.raises(ImportError):
        normalize_url(url)


def test_short_url_retains_token_without_redirect():
    item = import_url("https://vm.tiktok.com/ZMAbcd12/?is_from_webapp=1")
    assert item.url == "https://vm.tiktok.com/ZMAbcd12/"
    assert item.platform == "TikTok"


def test_text_hash_normalizes_whitespace_and_case():
    assert (
        import_text("  ЕГЭ русский\nсложные темы ").source_key
        == import_text("егэ  русский сложные ТЕМЫ").source_key
    )
    with pytest.raises(ImportError):
        import_text(" ")


def test_file_content_hash_and_bounds(tmp_path):
    one = tmp_path / "one.MP4"
    other = tmp_path / "other.mov"
    one.write_bytes(b"fake contents inspected by ffprobe during media processing")
    other.write_bytes(one.read_bytes())
    assert import_file(str(one)).source_key == import_file(str(other)).source_key
    with pytest.raises(ImportError):
        import_file(str(one), max_file_mb=0)
    one.write_bytes(b"")
    with pytest.raises(ImportError):
        import_file(str(one))


def test_csv_bom_optional_context_and_bad_row(tmp_path):
    path = tmp_path / "batch.csv"
    path.write_text(
        'url,context,title\nhttps://instagram.com/reel/ABCD,"ЕГЭ, русский",Название\n', encoding="utf-8-sig"
    )
    materials = import_csv(str(path))
    assert len(materials) == 1
    assert materials[0].context == "ЕГЭ, русский"
    path.write_text("url,context\nhttps://example.com/no,hello\n", encoding="utf-8")
    with pytest.raises(ImportError, match="Строка 2"):
        import_csv(str(path))


def test_context_limits():
    with pytest.raises(ImportError, match="100 000"):
        import_url("https://instagram.com/reel/ABCD", "x" * 100001)
