fn main() {
    // only run this build script when something in the native directory changes
    println!("cargo:rerun-if-changed=native");

    // declare the required libraries for the c++ files
    println!("cargo:rustc-link-lib=d3d11");
    println!("cargo:rustc-link-lib=dxgi");
    println!("cargo:rustc-link-lib=d3dcompiler");

    // build native files
    let mut build = cc::Build::new();
    build
        .cpp(true)
        .std("c++17")
        .include("native")
        .include("native/dependencies/imgui")
        .file("native/gui.cpp")
        .file("native/settings.cpp")
        .file("native/events.cpp")
        .file("native/dependencies/imgui/imgui.cpp")
        .file("native/dependencies/imgui/imgui_draw.cpp")
        .file("native/dependencies/imgui/imgui_widgets.cpp")
        .file("native/dependencies/imgui/imgui_tables.cpp")
        .file("native/dependencies/imgui/imgui_demo.cpp")
        .file("native/dependencies/imgui/backends/imgui_impl_win32.cpp")
        .file("native/dependencies/imgui/backends/imgui_impl_dx11.cpp")
        .compile("native");
}