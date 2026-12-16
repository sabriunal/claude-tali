install_data ('icons' / app_id + '.svg',
              install_dir: datadir / 'icons' / 'hicolor' / 'scalable' / 'apps')
install_data ('icons' / app_id + '-symbolic.svg',
              install_dir: datadir / 'icons' / 'hicolor' / 'symbolic' / 'apps')

resources = gnome.compile_resources ('tali-resources',
                                     app_id + '.gresource.xml',
                                     c_name: 'tali')

schema_file = install_data (app_id + '.gschema.xml',
              install_dir: datadir / 'glib-2.0' / 'schemas')

glib_compile_schemas = find_program('glib-compile-schemas', required: false)
if glib_compile_schemas.found()
  test('validate-schema', glib_compile_schemas,
    args: ['--strict', '--dry-run', meson.current_source_dir()])
endif

service_conf = configuration_data()
service_conf.set('app_id', app_id)
service_conf.set('bindir', bindir)
service_conf.set('binary', meson.project_name())
configure_file (input: app_id + '.service.in',
                output: app_id + '.service',
                install: true,
                install_dir: datadir / 'dbus-1' / 'services',
                configuration: service_conf)

desktop_file = i18n.merge_file (
                 input: app_id + '.desktop.in',
                 output: app_id + '.desktop',
                 install: true,
                 install_dir: datadir / 'applications',
                 po_dir: '../po',
                 type: 'desktop')

desktop_file_validate = find_program('desktop-file-validate', required: false)
if desktop_file_validate.found()
  test('validate-desktop', desktop_file_validate, args: [desktop_file])
endif

metainfo_file = i18n.merge_file (
                 input: app_id + '.metainfo.xml.in',
                 output: app_id + '.metainfo.xml',
                 install: true,
                 install_dir: datadir / 'metainfo',
                 po_dir: '../po')

appstreamcli = find_program('appstreamcli', required: false)
if appstreamcli.found()
  test('validate-metainfo', appstreamcli,
    args: ['validate', '--no-net', '--explain', metainfo_file])
endif

install_man ('claude-tali.6')
