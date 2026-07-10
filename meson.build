project(
    'cpp_raylib',
    'cpp',
    version: 'BETA-1.0.0',
    default_options: [
        'cpp_std=c++23',
        'warning_level=3',
        'buildtype=debugoptimized'
    ]
)

raylib = dependency('raylib', required: true)

executable(
    meson.project_name(),
    'src/main.cpp',
    dependencies: raylib,
    include_directories: include_directories('include'),
    install: true
)
