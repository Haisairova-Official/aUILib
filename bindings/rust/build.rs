fn main() {
    println!("cargo:rerun-if-env-changed=AUILIB_DIR");
    if let Some(dir) = std::env::var_os("AUILIB_DIR") {
        let path = std::path::PathBuf::from(dir);
        println!("cargo:rustc-link-search=native={}", path.display());
    }
}
