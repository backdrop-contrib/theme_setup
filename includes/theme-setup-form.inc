<?php

/**
 * @file
 * Form API integration for the Theme Setup library.
 */

/**
 * Returns the available setup operations grouped by section.
 */
function theme_setup_form_options() {
  return array(
    'dependencies' => array('title' => t('Modules and fields'), 'options' => array(
      'enable_modules' => array('#title' => t('Enable required modules'), '#description' => t('Enable modules defined in modules/modules.json.')),
      'import_fields' => array('#title' => t('Import field configurations'), '#description' => t('Import field definitions and instances using Backdrop CMI.')),
    )),
    'taxonomy' => array('title' => t('Taxonomy settings'), 'options' => array(
      'import_terms' => array('#title' => t('Import taxonomy terms')),
    )),
    'content' => array('title' => t('Content settings'), 'options' => array(
      'import_content' => array('#title' => t('Import sample content')),
    )),
    'menu' => array('title' => t('Menu settings'), 'options' => array(
      'import_menu_links' => array('#title' => t('Import menu links')),
    )),
    'views' => array('title' => t('Views settings'), 'options' => array(
      'update_views_filters' => array('#title' => t('Update Views taxonomy filters'), '#description' => t('Import taxonomy terms first.')),
    )),
    'layout' => array('title' => t('Layout settings'), 'options' => array(
      'layout_settings' => array('#title' => t('Apply layout settings'), '#description' => t('Configure existing layouts using settings.json.')),
      'layout_blocks' => array('#title' => t('Configure layout blocks'), '#description' => t('Add, remove, and configure blocks using blocks.json.')),
    )),
    'flush_image' => array('title' => t('Image styles'), 'options' => array(
      'flush_image_styles' => array('#title' => t('Flush image styles'), '#description' => t('Select the image styles to flush when saving the theme settings.')),
    )),
  );
}

/**
 * Adds selected setup operations to a theme settings form.
 *
 * NULL enables all supported operations; an empty array enables none.
 * The theme_setup value namespace and theme_setup_* element keys are reserved.
 */
function theme_setup_form(&$form, &$form_state, $options = NULL, $display = array()) {
  if (isset($form['#theme_setup_options']) || empty($form['theme']['#value'])) {
    return;
  }
  $theme = $form['theme']['#value'];
  $groups = theme_setup_form_options();
  $selected = array();
  foreach ($groups as $group) {
    foreach ($group['options'] as $key => $definition) {
      if ($options === NULL || in_array($key, $options, TRUE)) {
        $selected[] = $key;
      }
    }
  }

  // Initialize submit handlers if necessary.
  if (!isset($form['#submit'])) {
    $form['#submit'] = array();
  }

  // Ensure the core theme settings submit handler is registered.
  if (!in_array('system_theme_settings_submit', $form['#submit'], TRUE)) {
    $form['#submit'][] = 'system_theme_settings_submit';
  }

  if (!$selected) {
    return;
  }

  // Skip setup for themes without their own setup content.
  if (!is_dir(backdrop_get_path('theme', $theme) . '/settings-content')) {
    return;
  }

  $grouped = !empty($display['grouped']);

  if ($grouped) {
    $group_title = !empty($display['title'])
      ? $display['title']
      : t('Content and Display Settings');
  }
  // Never overwrite an existing theme element.
  foreach (array_merge(array('theme_setup', 'theme_setup_tabs', 'theme_setup_tabs__active_tab', 'theme_setup_grouped'), array_map(function ($key) { return 'theme_setup_' . $key; }, array_keys($groups))) as $key) {
    if (isset($form[$key])) {
      backdrop_set_message(t('Theme Setup could not be added because a reserved form key is already in use: @key.', array('@key' => $key)), 'warning');
      return;
    }
  }

  $dependency_options = array('enable_modules', 'import_fields', 'import_content');
  $blocked = FALSE;
  $message = '';
  if (array_intersect($selected, $dependency_options)) {
    require_once __DIR__ . '/theme-setup.inc';
    $requirements = theme_setup_module_requirements($theme);
    $blocked = !$requirements['valid'] || $requirements['missing'] || $requirements['invalid'];
    if ($requirements['invalid']) {
      $message = t('Invalid module names: @modules.', array('@modules' => implode(', ', $requirements['invalid'])));
    }
    elseif ($requirements['missing']) {
      $message = t('Missing required modules: @modules. Install them using the Project Installer.', array('@modules' => implode(', ', $requirements['missing'])));
    }
    elseif ($blocked) {
      $message = t('Module requirements could not be verified.');
    }
  }

  $form['theme_setup_tabs'] = array('#type' => 'vertical_tabs', '#title' => t('Theme setup'), '#weight' => -10);
  foreach ($groups as $group_key => $group) {
    $elements = array();
    foreach ($group['options'] as $key => $definition) {
      if (!in_array($key, $selected, TRUE)) {
        continue;
      }
      $element = $definition + array('#type' => 'checkbox', '#default_value' => 0);
      $element['#parents'] = array('theme_setup', $key);
      if ($key === 'flush_image_styles') {
        $element['#type'] = 'checkboxes';
        $element['#default_value'] = array();
        $element['#options'] = array();
        if (module_exists('image')) {
          foreach (image_styles() as $name => $style) {
            $element['#options'][$name] = !empty($style['label']) ? $style['label'] : $name;
          }
        }
        else {
          $element['#disabled'] = TRUE;
        }
      }
      if ($blocked && in_array($key, $dependency_options, TRUE)) {
        $element['#disabled'] = TRUE;
        $element['#description'] = (isset($element['#description']) ? $element['#description'] : '') . '<div class="messages warning">' . check_plain($message) . '</div>';
      }
      $elements[$key] = $element;
    }
    if ($elements) {
      $fieldset_key = $grouped
        ? 'theme_setup_grouped'
        : 'theme_setup_' . $group_key;

      if (!isset($form[$fieldset_key])) {
        $form[$fieldset_key] = array(
          '#type' => 'fieldset',
          '#title' => $grouped ? $group_title : $group['title'],
          '#group' => 'theme_setup_tabs',
        );
      }

      $form[$fieldset_key] += $elements;
    }
  }

  $form['#theme_setup_options'] = $selected;

  // Execute setup operations before saving theme settings.
  if (!in_array('theme_setup_form_submit', $form['#submit'], TRUE)) {
    array_unshift($form['#submit'], 'theme_setup_form_submit');
  }
  $file = substr(__FILE__, strlen(BACKDROP_ROOT) + 1);
  if (!isset($form_state['build_info']['files'])) {
    $form_state['build_info']['files'] = array();
  }
  if (!in_array($file, $form_state['build_info']['files'], TRUE)) {
    $form_state['build_info']['files'][] = $file;
  }
}

/**
 * Executes selected setup operations before core saves theme settings.
 */
function theme_setup_form_submit($form, &$form_state) {
  $actions = isset($form_state['values']['theme_setup']) && is_array($form_state['values']['theme_setup']) ? $form_state['values']['theme_setup'] : array();
  unset($form_state['values']['theme_setup'], $form_state['values']['theme_setup_tabs__active_tab']);
  $actions = array_intersect_key($actions, array_flip($form['#theme_setup_options']));
  $enable_modules = !empty($actions['enable_modules']);
  $import_fields = !empty($actions['import_fields']);
  $import_terms = !empty($actions['import_terms']);
  $import_content = !empty($actions['import_content']);
  $import_menu_links = !empty($actions['import_menu_links']);
  $update_views_filters = !empty($actions['update_views_filters']);
  $apply_layout_settings = !empty($actions['layout_settings']);
  $configure_layout_blocks = !empty($actions['layout_blocks']);
  $styles = !empty($actions['flush_image_styles']) && is_array($actions['flush_image_styles']) ? array_values(array_filter($actions['flush_image_styles'])) : array();

  if (!$enable_modules && !$import_fields && !$import_terms && !$import_content && !$import_menu_links && !$update_views_filters && !$apply_layout_settings && !$configure_layout_blocks && !$styles) {
    return;
  }
  $theme = $form['theme']['#value'];
  require_once __DIR__ . '/theme-setup.inc';
  if ($enable_modules || $import_fields || $import_content) {
    $requirements = theme_setup_module_requirements($theme);
    if (!$requirements['valid'] || $requirements['missing'] || $requirements['invalid']) {
      backdrop_set_message(t('Cannot proceed. Required modules could not be verified.'), 'error');
      return;
    }
    if ($requirements['disabled']) {
      if (!theme_setup_enable_modules($theme, $requirements)) {
        backdrop_set_message(t('Failed to enable required modules.'), 'error');
        return;
      }
      backdrop_set_message(t('Required modules enabled successfully.'));
    }
    elseif ($enable_modules) {
      backdrop_set_message(t('All required modules are already enabled.'));
    }
  }

  if ($import_fields) {
    if (theme_setup_import_fields($theme)) {
      backdrop_set_message(t('Field configurations imported successfully.'));
    }
    else {
      backdrop_set_message(t('Failed to import field configurations.'), 'error');
      return;
    }
  }

  // Import taxonomy terms.
  if ($import_terms) {
    if (theme_setup_import_terms($theme)) {
      backdrop_set_message(t('Taxonomy terms imported successfully.'));
    }
    else {
      backdrop_set_message(t('Some taxonomy terms could not be imported.'), 'warning');
    }
  }

  // Import sample content.
  if ($import_content) {
    if (theme_setup_import_content($theme)) {
      backdrop_set_message(t('Sample content imported successfully.'));
    }
    else {
      backdrop_set_message(t('Some sample content could not be imported.'), 'warning');
    }
  }

  // Import menu links.
  if ($import_menu_links) {
    if (theme_setup_import_menu_links($theme)) {
      backdrop_set_message(t('Menu links imported successfully.'));
    }
    else {
      backdrop_set_message(t('Some menu links could not be imported.'), 'warning');
    }
  }

  // Update taxonomy term IDs in Views filters.
  if ($update_views_filters) {
    if (theme_setup_update_views_filters($theme)) {
      backdrop_set_message(t('Views taxonomy filters updated successfully.'));
    }
    else {
      backdrop_set_message(t('Some Views taxonomy filters could not be updated.'), 'warning');
    }
  }

  // Apply layout settings.
  if ($apply_layout_settings) {
    if (theme_setup_apply_layout_settings($theme)) {
      backdrop_set_message(t('Layout settings applied successfully.'));
    }
    else {
      backdrop_set_message(t('Some layout settings could not be applied.'), 'warning');
    }
  }

  // Configure layout blocks.
  if ($configure_layout_blocks) {
    if (theme_setup_configure_layout_blocks($theme)) {
      backdrop_set_message(t('Layout blocks configured successfully.'));
    }
    else {
      backdrop_set_message(t('Some layout blocks could not be configured.'), 'warning');
    }
  }

  // Flush only the selected image styles.
  if (!empty($styles)) {
    if (theme_setup_flush_image_styles($styles)) {
      backdrop_set_message(t('Selected image styles have been flushed.'));
    }
    else {
      backdrop_set_message(t('Some image styles could not be flushed.'), 'warning');
    }
  }
}
