package main

import "path/filepath"

// Files forwarded are looked for among all downloaded, and go into the cache, indexed, when they are not.
func init() {
	forward_directory = func(purple_user_dir string) string {
		return filepath.Join(purple_user_dir, "whatsapp-media")
	}
	find_downloaded = func(sha256_hex string, length uint64) string {
		return downloaded_media.find(sha256_hex, length)
	}
	note_downloaded = func(sha256_hex string, length uint64, path string) {
		downloaded_media.add(sha256_hex, length, path)
	}
}
