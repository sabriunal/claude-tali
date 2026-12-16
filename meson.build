project ('claude-tali', ['c'],
         version: '49.0',
         license: 'GPL-2.0-or-later',
         default_options: [
             'warning_level=1',
             'buildtype=debugoptimized',
         ],
         meson_version: '>= 1.1')

app_id = 'io.github.sabriunal.claude-tali'
resource_path = '/io/github/sabriunal/claude-tali'

gnome = import ('gnome')
i18n = import ('i18n')

# Paths
config_h_dir = include_directories('.')
localedir = get_option ('prefix') / get_option ('localedir')
datadir = get_option ('prefix') / get_option ('datadir')
bindir = get_option ('prefix') / get_option ('bindir')

# Dependencies
gtk_dep = dependency ('gtk4', version: '>= 4.18')
adw_dep = dependency ('libadwaita-1', version: '>= 1.8')
gee_dep = dependency ('gee-0.8', version: '>= 0.14.0')

libgnome_games_support = subproject ('libgnome-games-support',
  default_options: [
    'superproject_name=' + meson.project_name(),
  ],
)
gnome_games_dep = libgnome_games_support.get_variable ('lggs_dependency')

# Configuration
conf = configuration_data()
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('APP_ID', app_id)
conf.set_quoted('RESOURCE_PATH', resource_path)
conf.set_quoted('PACKAGE_URL', 'https://github.com/sabriunal/claude-tali')
conf.set_quoted('GETTEXT_PACKAGE', meson.project_name())
conf.set_quoted('LOCALEDIR', localedir)
configure_file(output: 'config.h', configuration: conf)

subdir ('po')
subdir ('data')
subdir ('help')
subdir ('src')

gnome.post_install(
  glib_compile_schemas: true,
  gtk_update_icon_cache: true,
  update_desktop_database: true,
)
