<?php

/**
 * Implements hook_form_system_theme_settings_alter().
 */
function theme_setup_form_system_theme_settings_alter(&$form, &$form_state) {

  require_once __DIR__ . '/includes/theme-setup-form.inc';

  theme_setup_form($form, $form_state, array(
    'import_terms',
    'import_content',
    'import_menu_links',
    'update_views_filters',
    'layout_settings',
    'layout_blocks',
    'flush_image_styles',
  ), array(
    'grouped' => TRUE,
  ));
}