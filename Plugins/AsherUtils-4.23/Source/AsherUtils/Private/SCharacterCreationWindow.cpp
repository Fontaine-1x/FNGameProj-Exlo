#include "SCharacterCreationWindow.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SSeparator.h"
#include "EditorStyleSet.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "AthenaCharacterItemDefinition.h"
#include "FortHeroType.h"
#include "FortHeroSpecialization.h"
#include "CustomCharacterPart.h"
#include "CustomCharacterFaceData.h"
#include "CustomCharacterHeadData.h"
#include "AssetRegistryModule.h"
#include "Misc/MessageDialog.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "FileHelpers.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimMontage.h"
#include "Misc/Paths.h"
#include "AssetThumbnail.h"
#include "ThumbnailRendering/ThumbnailManager.h"
#include "Styling/SlateIconFinder.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyCustomizationHelpers.h"

#define LOCTEXT_NAMESPACE "SCharacterCreationWindow"

// Helper function for UE 4.23 compatibility
static FString GetAssetName(const FString& Path)
{
	if (Path.IsEmpty())
		return TEXT("None");
	
	FString Filename = Path;
	int32 LastSlash;
	if (Filename.FindLastChar('/', LastSlash))
	{
		Filename = Filename.RightChop(LastSlash + 1);
	}
	
	int32 DotIndex;
	if (Filename.FindLastChar('.', DotIndex))
	{
		Filename = Filename.Left(DotIndex);
	}
	
	return Filename;
}

// Macro to create asset picker row
#define ASSET_PICKER_ROW(LabelText, PathVar, AssetClass) \
	+ SScrollBox::Slot() \
	.Padding(0, 2) \
	[ \
		SNew(SHorizontalBox) \
		+ SHorizontalBox::Slot() \
		.AutoWidth() \
		.VAlign(VAlign_Center) \
		.Padding(0, 0, 10, 0) \
		[ \
			SNew(SBox) \
			.WidthOverride(120) \
			[ \
				SNew(STextBlock) \
				.Text(LOCTEXT(#PathVar, LabelText)) \
			] \
		] \
		+ SHorizontalBox::Slot() \
		.FillWidth(1.0f) \
		[ \
			SNew(SObjectPropertyEntryBox) \
			.AllowedClass(AssetClass::StaticClass()) \
			.ObjectPath_Lambda([this]() { return PathVar; }) \
			.OnObjectChanged_Lambda([this](const FAssetData& AssetData) { \
				PathVar = AssetData.IsValid() ? AssetData.ObjectPath.ToString() : TEXT(""); \
			}) \
			.AllowClear(true) \
			.DisplayUseSelected(true) \
			.DisplayBrowse(true) \
			.DisplayThumbnail(true) \
			.ThumbnailPool(ThumbnailPool) \
		] \
	]

void SCharacterCreationWindow::Construct(const FArguments& InArgs)
{
	// Initialize defaults
	SkinCodeName = TEXT("CharacterIDHere");
	DisplayName = TEXT("Get from fn.gg or fmodel");
	Description = TEXT("new cid");
	Gender = EFortCustomGender::Both;
	BodyType = EFortCustomBodyType::All;
	NotifyType = TEXT("");
	
	SkelMeshBodyPath = TEXT("");
	SkelMeshHeadPath = TEXT("");
	SkelMeshFaceAccPath = TEXT("");
	IconLPath = TEXT("");
	IconPath = TEXT("");
	ABPBodyPath = TEXT("");
	ABPHeadPath = TEXT("");
	ABPFaceAccPath = TEXT("");
	BaseHeroTypePath = TEXT("");
	BaseHSPath = TEXT("");
	BaseCPPath = TEXT("");
	BaseCIDPath = TEXT("");
	FrontEndItemMontagePath = TEXT("");
	CustomSurgePath = TEXT("");
	
	// Initialize thumbnail pool
	ThumbnailPool = MakeShareable(new FAssetThumbnailPool(24, false));
	
	// Setup Gender options
	GenderOptions.Add(MakeShareable(new FString("Male")));
	GenderOptions.Add(MakeShareable(new FString("Female")));
	GenderOptions.Add(MakeShareable(new FString("Both")));
	SelectedGender = GenderOptions[2]; // Default to Both
	
	// Setup Body Type options
	BodyTypeOptions.Add(MakeShareable(new FString("Small")));
	BodyTypeOptions.Add(MakeShareable(new FString("Medium")));
	BodyTypeOptions.Add(MakeShareable(new FString("Large")));
	BodyTypeOptions.Add(MakeShareable(new FString("All")));
	SelectedBodyType = BodyTypeOptions[3]; // Default to All
	
	LoadSettings();
	
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FEditorStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(8.0f)
		[
			SNew(SVerticalBox)
			
			// Title
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0, 0, 0, 10)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("WindowTitle", "Create Character"))
				.Font(FEditorStyle::GetFontStyle("HeadingExtraSmall"))
			]
			
			// Scrollable content
			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SNew(SScrollBox)
				
				// Skin Code Name
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SkinCodeName", "CID"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text(FText::FromString(SkinCodeName))
						.OnTextChanged(this, &SCharacterCreationWindow::OnSkinCodeNameChanged)
					]
				]
				
				// Display Name
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("DisplayName", "Display Name"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text(FText::FromString(DisplayName))
						.OnTextChanged(this, &SCharacterCreationWindow::OnDisplayNameChanged)
					]
				]
				
				// Description
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("Description", "Description"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text(FText::FromString(Description))
						.OnTextChanged(this, &SCharacterCreationWindow::OnDescriptionChanged)
					]
				]
				
				// Gender
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("Gender", "Gender"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SComboBox<TSharedPtr<FString>>)
						.OptionsSource(&GenderOptions)
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
						{
							return SNew(STextBlock).Text(FText::FromString(*Item));
						})
						.OnSelectionChanged(this, &SCharacterCreationWindow::OnGenderChanged)
						.Content()
						[
							SNew(STextBlock)
							.Text_Lambda([this]() { return FText::FromString(*SelectedGender); })
						]
					]
				]
				
				// Body Type
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("BodyType", "Body Type"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SComboBox<TSharedPtr<FString>>)
						.OptionsSource(&BodyTypeOptions)
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
						{
							return SNew(STextBlock).Text(FText::FromString(*Item));
						})
						.OnSelectionChanged(this, &SCharacterCreationWindow::OnBodyTypeChanged)
						.Content()
						[
							SNew(STextBlock)
							.Text_Lambda([this]() { return FText::FromString(*SelectedBodyType); })
						]
					]
				]
				
				// Notify Type
					/*
									+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("NotifyType", "Notify Type"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text(FText::FromString(NotifyType))
						.OnTextChanged(this, &SCharacterCreationWindow::OnNotifyTypeChanged)
					]
				]
				*/

				
				// Output Path (SurgePath override)
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("OutputPath", "Output Path"))
							.ToolTipText(LOCTEXT("OutputPathTip", "Override the output folder. Leave blank to auto-generate: /Game/Surge/Characters/{Gender}/{CID}"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SEditableTextBox)
						.Text_Lambda([this]() { return FText::FromString(CustomSurgePath); })
						.HintText(LOCTEXT("OutputPathHint", "/Game/Surge/Characters/{Gender}/{CID}  (auto)"))
						.OnTextChanged(this, &SCharacterCreationWindow::OnCustomSurgePathChanged)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(4, 0, 0, 0)
					[
						SNew(SButton)
						.Text(LOCTEXT("BrowsePath", "..."))
						.ToolTipText(LOCTEXT("BrowsePathTip", "Browse for an output folder in the Content Browser"))
						.OnClicked(this, &SCharacterCreationWindow::OnBrowseSurgePath)
					]
				]

				// Separator
				+ SScrollBox::Slot()
				.Padding(0, 10)
				[
					SNew(SSeparator)
				]
				
				// Skel Mesh - Body
				+ SScrollBox::Slot()
				.Padding(0, 2)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0, 0, 10, 0)
					[
						SNew(SBox)
						.WidthOverride(120)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SkelMeshBody", "Skel Mesh - Body"))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SObjectPropertyEntryBox)
						.AllowedClass(USkeletalMesh::StaticClass())
						.ObjectPath_Lambda([this]() { return SkelMeshBodyPath; })
						.OnObjectChanged_Lambda([this](const FAssetData& AssetData) {
							SkelMeshBodyPath = AssetData.IsValid() ? AssetData.ObjectPath.ToString() : TEXT("");
						})
						.AllowClear(true)
						.DisplayUseSelected(true)
						.DisplayBrowse(true)
						.DisplayThumbnail(true)
						.ThumbnailPool(ThumbnailPool)
					]
				]
				
				// Skel Mesh - Head
				ASSET_PICKER_ROW("Skel Mesh - Head", SkelMeshHeadPath, USkeletalMesh)
				
				// Skel Mesh - Face Acc
				ASSET_PICKER_ROW("Skel Mesh - Face Acc", SkelMeshFaceAccPath, USkeletalMesh)
				
				// Icon L
				ASSET_PICKER_ROW("Icon L", IconLPath, UTexture2D)
				
				// Icon
				ASSET_PICKER_ROW("Icon", IconPath, UTexture2D)
				
				// ABP - Body
				ASSET_PICKER_ROW("ABP - Body", ABPBodyPath, UAnimBlueprint)
				
				// ABP - Head
				ASSET_PICKER_ROW("ABP - Head", ABPHeadPath, UAnimBlueprint)
				
				// ABP - Face Acc
				ASSET_PICKER_ROW("ABP - Face Acc", ABPFaceAccPath, UAnimBlueprint)
				
				// Separator
				+ SScrollBox::Slot()
				.Padding(0, 10)
				[
					SNew(SSeparator)
				]
				
				// Base Hero Type
				ASSET_PICKER_ROW("Base Hero Type", BaseHeroTypePath, UFortHeroType)
				
				// Base HS
				ASSET_PICKER_ROW("Base HS", BaseHSPath, UFortHeroSpecialization)
				
				// Base CP
				ASSET_PICKER_ROW("Base CP", BaseCPPath, UCustomCharacterPart)
				
				// Base CID
				ASSET_PICKER_ROW("Base CID", BaseCIDPath, UAthenaCharacterItemDefinition)
				
				// FrontEnd Item Montage
				ASSET_PICKER_ROW("FrontEnd Montage", FrontEndItemMontagePath, UAnimMontage)
				
				// Separator
				+ SScrollBox::Slot()
				.Padding(0, 10)
				[
					SNew(SSeparator)
				]
			]
			
			// Buttons
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0, 10, 0, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0, 0, 5, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("OK", "OK"))
					.OnClicked(this, &SCharacterCreationWindow::OnCreateCharacterClicked)
				]
				
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.Text(LOCTEXT("Cancel", "Cancel"))
					.OnClicked(this, &SCharacterCreationWindow::OnCancelClicked)
				]
			]
		]
	];
}

void SCharacterCreationWindow::OnSkinCodeNameChanged(const FText& NewText)
{
	SkinCodeName = NewText.ToString();
}

void SCharacterCreationWindow::OnDisplayNameChanged(const FText& NewText)
{
	DisplayName = NewText.ToString();
}

void SCharacterCreationWindow::OnDescriptionChanged(const FText& NewText)
{
	Description = NewText.ToString();
}

void SCharacterCreationWindow::OnGenderChanged(TSharedPtr<FString> NewValue, ESelectInfo::Type SelectInfo)
{
	SelectedGender = NewValue;
	if (*NewValue == "Male")
		Gender = EFortCustomGender::Male;
	else if (*NewValue == "Female")
		Gender = EFortCustomGender::Female;
	else
		Gender = EFortCustomGender::Both;
}

void SCharacterCreationWindow::OnBodyTypeChanged(TSharedPtr<FString> NewValue, ESelectInfo::Type SelectInfo)
{
	SelectedBodyType = NewValue;
	if (*NewValue == "Small")
		BodyType = EFortCustomBodyType::Small;
	else if (*NewValue == "Medium")
		BodyType = EFortCustomBodyType::Medium;
	else if (*NewValue == "Large")
		BodyType = EFortCustomBodyType::Large;
	else
		BodyType = EFortCustomBodyType::All;
}

void SCharacterCreationWindow::OnNotifyTypeChanged(const FText& NewText)
{
	NotifyType = NewText.ToString();
}

void SCharacterCreationWindow::OnCustomSurgePathChanged(const FText& NewText)
{
	CustomSurgePath = NewText.ToString();
}

FReply SCharacterCreationWindow::OnBrowseSurgePath()
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");

	FPathPickerConfig PathPickerConfig;
	PathPickerConfig.DefaultPath = CustomSurgePath.IsEmpty() ? TEXT("/Game") : CustomSurgePath;
	PathPickerConfig.bAllowContextMenu = false;
	PathPickerConfig.bFocusSearchBoxWhenOpened = true;
	PathPickerConfig.OnPathSelected = FOnPathSelected::CreateLambda([this](const FString& SelectedPath)
	{
		CustomSurgePath = SelectedPath;
		FSlateApplication::Get().DismissAllMenus();
	});

	TSharedRef<SWidget> PathPickerWidget = ContentBrowserModule.Get().CreatePathPicker(PathPickerConfig);

	TSharedRef<SWidget> PickerPopup = SNew(SBox)
		.WidthOverride(300.0f)
		.HeightOverride(400.0f)
		[
			PathPickerWidget
		];

	FSlateApplication::Get().PushMenu(
		ParentWindow.ToSharedRef(),
		FWidgetPath(),
		PickerPopup,
		FSlateApplication::Get().GetCursorPos(),
		FPopupTransitionEffect(FPopupTransitionEffect::ContextMenu)
	);

	return FReply::Handled();
}

FReply SCharacterCreationWindow::OnCreateCharacterClicked()
{
	SaveSettings();
	CreateCharacterAssets();
	
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}
	
	return FReply::Handled();
}

FReply SCharacterCreationWindow::OnCancelClicked()
{
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}
	
	return FReply::Handled();
}

TSharedRef<SWidget> SCharacterCreationWindow::MakeThumbnailWidget(const FString& AssetPath)
{
	if (AssetPath.IsEmpty())
	{
		return SNew(SBox)
			.WidthOverride(64)
			.HeightOverride(64)
			[
				SNew(SBorder)
				.BorderBackgroundColor(FLinearColor(0.1f, 0.1f, 0.1f, 1.0f))
			];
	}
	
	FAssetData AssetData = FAssetData(LoadObject<UObject>(nullptr, *AssetPath));
	
	if (!AssetData.IsValid())
	{
		return SNew(SBox)
			.WidthOverride(64)
			.HeightOverride(64)
			[
				SNew(SBorder)
				.BorderBackgroundColor(FLinearColor(0.1f, 0.1f, 0.1f, 1.0f))
			];
	}
	
	TSharedPtr<FAssetThumbnail> AssetThumbnail = MakeShareable(new FAssetThumbnail(AssetData, 64, 64, ThumbnailPool));
	
	return SNew(SBox)
		.WidthOverride(64)
		.HeightOverride(64)
		[
			AssetThumbnail->MakeThumbnailWidget()
		];
}

void SCharacterCreationWindow::LoadSettings()
{
	GConfig->GetString(TEXT("AsherUtils"), TEXT("SkinCodeName"), SkinCodeName, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("DisplayName"), DisplayName, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("Description"), Description, GEditorPerProjectIni);
	// ONLY load base asset paths - mesh/ABP/icon paths reset each session
	GConfig->GetString(TEXT("AsherUtils"), TEXT("BaseHeroTypePath"), BaseHeroTypePath, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("BaseHSPath"), BaseHSPath, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("BaseCPPath"), BaseCPPath, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("BaseCIDPath"), BaseCIDPath, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("FrontEndItemMontagePath"), FrontEndItemMontagePath, GEditorPerProjectIni);
	GConfig->GetString(TEXT("AsherUtils"), TEXT("CustomSurgePath"), CustomSurgePath, GEditorPerProjectIni);
}

void SCharacterCreationWindow::SaveSettings()
{
	GConfig->SetString(TEXT("AsherUtils"), TEXT("SkinCodeName"), *SkinCodeName, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("DisplayName"), *DisplayName, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("Description"), *Description, GEditorPerProjectIni);
	// ONLY save base asset paths - mesh/ABP/icon paths do NOT persist
	GConfig->SetString(TEXT("AsherUtils"), TEXT("BaseHeroTypePath"), *BaseHeroTypePath, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("BaseHSPath"), *BaseHSPath, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("BaseCPPath"), *BaseCPPath, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("BaseCIDPath"), *BaseCIDPath, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("FrontEndItemMontagePath"), *FrontEndItemMontagePath, GEditorPerProjectIni);
	GConfig->SetString(TEXT("AsherUtils"), TEXT("CustomSurgePath"), *CustomSurgePath, GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}

void SCharacterCreationWindow::BrowseForAsset(FString& OutPath, UClass* AssetClass)
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	
	FAssetPickerConfig AssetPickerConfig;
	AssetPickerConfig.SelectionMode = ESelectionMode::Single;
	AssetPickerConfig.InitialAssetViewType = EAssetViewType::List;
	AssetPickerConfig.bFocusSearchBoxWhenOpened = true;
	AssetPickerConfig.bAllowNullSelection = false;
	AssetPickerConfig.bShowBottomToolbar = true;
	AssetPickerConfig.bAutohideSearchBar = false;
	AssetPickerConfig.bAllowDragging = false;
	AssetPickerConfig.bCanShowClasses = false;
	AssetPickerConfig.bShowPathInColumnView = true;
	AssetPickerConfig.bShowTypeInColumnView = false;
	AssetPickerConfig.bSortByPathInColumnView = false;
	
	if (AssetClass)
	{
		AssetPickerConfig.Filter.ClassNames.Add(AssetClass->GetFName());
	}
	
	AssetPickerConfig.OnAssetSelected = FOnAssetSelected::CreateLambda([&OutPath, AssetClass](const FAssetData& AssetData) {
		if (AssetClass && AssetClass->GetName() == TEXT("AnimBlueprint"))
		{
			OutPath = AssetData.ObjectPath.ToString() + TEXT("_C");
		}
		else
		{
			OutPath = AssetData.ObjectPath.ToString();
		}
		FSlateApplication::Get().DismissAllMenus();
	});
	
	TSharedRef<SWidget> AssetPickerWidget = ContentBrowserModule.Get().CreateAssetPicker(AssetPickerConfig);
	
	FSlateApplication::Get().PushMenu(
		ParentWindow.ToSharedRef(),
		FWidgetPath(),
		AssetPickerWidget,
		FSlateApplication::Get().GetCursorPos(),
		FPopupTransitionEffect(FPopupTransitionEffect::ContextMenu)
	);
}

void SCharacterCreationWindow::CreateCharacterAssets()
{
	if (SkinCodeName.IsEmpty())
	{
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("EmptyName", "CID cannot be empty!"));
		return;
	}
	
	// Determine gender folder
	FString GenderFolder;
	if (Gender == EFortCustomGender::Male)
		GenderFolder = TEXT("Male");
	else if (Gender == EFortCustomGender::Female)
		GenderFolder = TEXT("Female");
	else
		GenderFolder = TEXT("Both");
	
	// Folder structure: Parts in /Game/Surge/Characters/{Gender}/{ID}/CharacterParts/
	// CID in /Game/Athena/Items/Cosmetics/Characters/
	// Use custom output path if the user specified one, otherwise auto-generate
	FString SurgePath;
	if (!CustomSurgePath.IsEmpty())
	{
		SurgePath = CustomSurgePath;
	}
	else
	{
		SurgePath = FString::Printf(TEXT("/Game/Surge/Characters/%s/%s"), *GenderFolder, *SkinCodeName);
	}
	FString PartsPath = SurgePath / TEXT("CharacterParts");
	FString CharacterDefPath = TEXT("/Game/Athena/Items/Cosmetics/Characters");
	
	TArray<UObject*> CreatedAssets;
	
	// Create Character Parts (Head, Body, Face) - with optional base CP duplication
	TArray<UCustomCharacterPart*> CharacterParts;
	
	struct FPartInfo
	{
		FString Name;
		EFortCustomPartType Type;
		FString MeshPath;
		FString ABPPath;
	};
	
	TArray<FPartInfo> Parts = {
		{ TEXT("Head"), EFortCustomPartType::Head, SkelMeshHeadPath, ABPHeadPath },
		{ TEXT("Body"), EFortCustomPartType::Body, SkelMeshBodyPath, ABPBodyPath },
		{ TEXT("Face"), EFortCustomPartType::Face, SkelMeshFaceAccPath, ABPFaceAccPath }
	};
	
	// Load base CP if provided
	UCustomCharacterPart* BaseCP = nullptr;
	if (!BaseCPPath.IsEmpty())
	{
		BaseCP = LoadObject<UCustomCharacterPart>(nullptr, *BaseCPPath);
	}
	
	for (const FPartInfo& PartInfo : Parts)
	{
		FString PartName = FString::Printf(TEXT("CP_%s_%s"), *SkinCodeName, *PartInfo.Name);
		FString PackageName = PartsPath / PartName;
		
		UPackage* Package = CreatePackage(nullptr, *PackageName);
		UCustomCharacterPart* CharacterPart = nullptr;
		
		// Duplicate from base if available, otherwise create new
		if (BaseCP)
		{
			CharacterPart = DuplicateObject<UCustomCharacterPart>(BaseCP, Package, *PartName);
			if (CharacterPart)
			{
				CharacterPart->SetFlags(RF_Public | RF_Standalone);
				// Update part-specific properties
				CharacterPart->CharacterPartType = PartInfo.Type;
			}
		}
		else
		{
			CharacterPart = NewObject<UCustomCharacterPart>(Package, *PartName, RF_Public | RF_Standalone);
		}
		
		if (CharacterPart)
		{
			CharacterPart->CharacterPartType = PartInfo.Type;
			CharacterPart->GenderPermitted = Gender;
			CharacterPart->BodyTypesPermitted = BodyType.GetValue();
			
			// Set skeletal mesh if provided using reflection
			if (!PartInfo.MeshPath.IsEmpty())
			{
				USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *PartInfo.MeshPath);
				if (Mesh)
				{
					UProperty* SkeletalMeshProperty = CharacterPart->GetClass()->FindPropertyByName(FName("SkeletalMesh"));
					if (SkeletalMeshProperty)
					{
						TSoftObjectPtr<USkeletalMesh>* SkeletalMeshPtr = SkeletalMeshProperty->ContainerPtrToValuePtr<TSoftObjectPtr<USkeletalMesh>>(CharacterPart);
						if (SkeletalMeshPtr)
						{
							*SkeletalMeshPtr = TSoftObjectPtr<USkeletalMesh>(Mesh);
						}
					}
				}
			}
			
			// --- FaceAcc special handling ---
			// For the Face (FaceAcc) part: assign UCustomCharacterFaceData as AdditionalData
			// and clear MasterSkeletalMeshes directly on the CharacterPart.
			// For all other parts: use PostEditChangeProperty to let UE initialise AdditionalData
			// normally, then set the ABP via reflection.
			if (PartInfo.Type == EFortCustomPartType::Face)
			{
				// Create a UCustomCharacterFaceData instance owned by this package
				UCustomCharacterFaceData* FaceData = NewObject<UCustomCharacterFaceData>(
					CharacterPart, UCustomCharacterFaceData::StaticClass(),
					NAME_None, RF_Public | RF_Standalone);
				
				UProperty* AdditionalDataProp = CharacterPart->GetClass()->FindPropertyByName(FName("AdditionalData"));
				if (AdditionalDataProp)
				{
					UObject** AdditionalDataPtr = AdditionalDataProp->ContainerPtrToValuePtr<UObject*>(CharacterPart);
					if (AdditionalDataPtr)
					{
						*AdditionalDataPtr = FaceData;
					}
				}
				
				// Clear MasterSkeletalMeshes on the part itself (not on AdditionalData)
				UProperty* MasterMeshesProp = CharacterPart->GetClass()->FindPropertyByName(FName("MasterSkeletalMeshes"));
				if (MasterMeshesProp)
				{
					TArray<TSoftObjectPtr<USkeletalMesh>>* MasterMeshesPtr = MasterMeshesProp->ContainerPtrToValuePtr<TArray<TSoftObjectPtr<USkeletalMesh>>>(CharacterPart);
					if (MasterMeshesPtr)
					{
						MasterMeshesPtr->Empty();
					}
				}
				
				// Set ABP on FaceData if provided
				if (!PartInfo.ABPPath.IsEmpty())
				{
					FString ABPClassPath = PartInfo.ABPPath;
					if (!ABPClassPath.EndsWith(TEXT("_C")))
					{
						ABPClassPath += TEXT("_C");
					}
					UClass* ABPClass = LoadObject<UClass>(nullptr, *ABPClassPath);
					if (ABPClass)
					{
						UProperty* AnimClassProp = FaceData->GetClass()->FindPropertyByName(FName("AnimClass"));
						if (AnimClassProp)
						{
							TSoftClassPtr<UAnimInstance>* AnimClassPtr = AnimClassProp->ContainerPtrToValuePtr<TSoftClassPtr<UAnimInstance>>(FaceData);
							if (AnimClassPtr)
							{
								*AnimClassPtr = TSoftClassPtr<UAnimInstance>(ABPClass);
							}
						}
					}
				}
#if WITH_EDITOR
				FPropertyChangedEvent PropChangeEvent(nullptr);
				CharacterPart->PostEditChangeProperty(PropChangeEvent);
#endif
			}
			else if (PartInfo.Type == EFortCustomPartType::Head)
			{
				// Head: assign UCustomCharacterHeadData as AdditionalData and clear MasterSkeletalMeshes,
				// mirroring the same pattern used for FaceAcc.
				UCustomCharacterHeadData* HeadData = NewObject<UCustomCharacterHeadData>(
					CharacterPart, UCustomCharacterHeadData::StaticClass(),
					NAME_None, RF_Public | RF_Standalone);

				UProperty* AdditionalDataProp = CharacterPart->GetClass()->FindPropertyByName(FName("AdditionalData"));
				if (AdditionalDataProp)
				{
					UObject** AdditionalDataPtr = AdditionalDataProp->ContainerPtrToValuePtr<UObject*>(CharacterPart);
					if (AdditionalDataPtr)
					{
						*AdditionalDataPtr = HeadData;
					}
				}

				// Clear MasterSkeletalMeshes on the part itself
				UProperty* MasterMeshesProp = CharacterPart->GetClass()->FindPropertyByName(FName("MasterSkeletalMeshes"));
				if (MasterMeshesProp)
				{
					TArray<TSoftObjectPtr<USkeletalMesh>>* MasterMeshesPtr = MasterMeshesProp->ContainerPtrToValuePtr<TArray<TSoftObjectPtr<USkeletalMesh>>>(CharacterPart);
					if (MasterMeshesPtr)
					{
						MasterMeshesPtr->Empty();
					}
				}

				// Set ABP on HeadData if provided
				if (!PartInfo.ABPPath.IsEmpty())
				{
					FString ABPClassPath = PartInfo.ABPPath;
					if (!ABPClassPath.EndsWith(TEXT("_C")))
					{
						ABPClassPath += TEXT("_C");
					}
					UClass* ABPClass = LoadObject<UClass>(nullptr, *ABPClassPath);
					if (ABPClass)
					{
						UProperty* AnimClassProp = HeadData->GetClass()->FindPropertyByName(FName("AnimClass"));
						if (AnimClassProp)
						{
							TSoftClassPtr<UAnimInstance>* AnimClassPtr = AnimClassProp->ContainerPtrToValuePtr<TSoftClassPtr<UAnimInstance>>(HeadData);
							if (AnimClassPtr)
							{
								*AnimClassPtr = TSoftClassPtr<UAnimInstance>(ABPClass);
							}
						}
					}
				}
#if WITH_EDITOR
				FPropertyChangedEvent PropChangeEvent(nullptr);
				CharacterPart->PostEditChangeProperty(PropChangeEvent);
#endif
			}
			else
			{
				// Body: let UE initialise AdditionalData via PostEditChangeProperty,
				// then wire up the ABP. MasterSkeletalMeshes is left intact on Body.
#if WITH_EDITOR
				FPropertyChangedEvent PropChangeEvent(nullptr);
				CharacterPart->PostEditChangeProperty(PropChangeEvent);

				if (!PartInfo.ABPPath.IsEmpty())
				{
					FString ABPClassPath = PartInfo.ABPPath;
					if (!ABPClassPath.EndsWith(TEXT("_C")))
					{
						ABPClassPath += TEXT("_C");
					}
					UClass* ABPClass = LoadObject<UClass>(nullptr, *ABPClassPath);
					if (ABPClass)
					{
						UProperty* AdditionalDataProp = CharacterPart->GetClass()->FindPropertyByName(FName("AdditionalData"));
						if (AdditionalDataProp)
						{
							UObject** AdditionalDataPtr = AdditionalDataProp->ContainerPtrToValuePtr<UObject*>(CharacterPart);
							if (AdditionalDataPtr && *AdditionalDataPtr)
							{
								UObject* AdditionalData = *AdditionalDataPtr;
								UProperty* AnimClassProp = AdditionalData->GetClass()->FindPropertyByName(FName("AnimClass"));
								if (AnimClassProp)
								{
									TSoftClassPtr<UAnimInstance>* AnimClassPtr = AnimClassProp->ContainerPtrToValuePtr<TSoftClassPtr<UAnimInstance>>(AdditionalData);
									if (AnimClassPtr)
									{
										*AnimClassPtr = TSoftClassPtr<UAnimInstance>(ABPClass);
										AdditionalData->MarkPackageDirty();
										AdditionalData->PostEditChange();
									}
								}
							}
						}
					}
				}

				CharacterPart->PostEditChangeProperty(PropChangeEvent);
#endif
			}
			
			FAssetRegistryModule::AssetCreated(CharacterPart);
			Package->MarkPackageDirty();
			
			CharacterParts.Add(CharacterPart);
			CreatedAssets.Add(CharacterPart);
		}
	}
	
	// Create Hero Specialization at /Game/Surge/Characters/{Gender}/{ID}/HS_{ID}
	FString SpecializationName = FString::Printf(TEXT("HS_%s"), *SkinCodeName);
	FString SpecializationPackageName = SurgePath / SpecializationName;
	
	UPackage* SpecializationPackage = CreatePackage(nullptr, *SpecializationPackageName);
	UFortHeroSpecialization* HeroSpecialization = nullptr;
	
	// Duplicate from base if available
	if (!BaseHSPath.IsEmpty())
	{
		UFortHeroSpecialization* BaseHS = LoadObject<UFortHeroSpecialization>(nullptr, *BaseHSPath);
		if (BaseHS)
		{
			HeroSpecialization = DuplicateObject<UFortHeroSpecialization>(BaseHS, SpecializationPackage, *SpecializationName);
			if (HeroSpecialization)
			{
				HeroSpecialization->SetFlags(RF_Public | RF_Standalone);
			}
		}
	}
	
	if (!HeroSpecialization)
	{
		HeroSpecialization = NewObject<UFortHeroSpecialization>(SpecializationPackage, *SpecializationName, RF_Public | RF_Standalone);
	}
	
	if (HeroSpecialization)
	{
		// Use reflection to set private CharacterParts array
		UProperty* CharacterPartsProperty = HeroSpecialization->GetClass()->FindPropertyByName(FName("CharacterParts"));
		if (CharacterPartsProperty)
		{
			TArray<TSoftObjectPtr<UCustomCharacterPart>>* CharacterPartsPtr = CharacterPartsProperty->ContainerPtrToValuePtr<TArray<TSoftObjectPtr<UCustomCharacterPart>>>(HeroSpecialization);
			if (CharacterPartsPtr)
			{
				CharacterPartsPtr->Empty();
				for (UCustomCharacterPart* Part : CharacterParts)
				{
					CharacterPartsPtr->Add(TSoftObjectPtr<UCustomCharacterPart>(Part));
				}
			}
		}
		
		// Set AlterationType to "Hero Specialization Tier One Slot"
		UProperty* AlterationSlotsProperty = HeroSpecialization->GetClass()->FindPropertyByName(FName("AlterationSlots"));
		if (AlterationSlotsProperty)
		{
			TArray<FName>* AlterationSlotsPtr = AlterationSlotsProperty->ContainerPtrToValuePtr<TArray<FName>>(HeroSpecialization);
			if (AlterationSlotsPtr)
			{
				AlterationSlotsPtr->Empty();
				AlterationSlotsPtr->Add(FName("Hero Specialization Tier One Slot"));
			}
		}
		
		FAssetRegistryModule::AssetCreated(HeroSpecialization);
		SpecializationPackage->MarkPackageDirty();
		CreatedAssets.Add(HeroSpecialization);
	}
	
	// Create Hero Type at /Game/Surge/Characters/{Gender}/{ID}/Hero_{ID}
	FString HeroTypeName = FString::Printf(TEXT("Hero_%s"), *SkinCodeName);
	FString HeroTypePackageName = SurgePath / HeroTypeName;
	
	UPackage* HeroTypePackage = CreatePackage(nullptr, *HeroTypePackageName);
	UFortHeroType* HeroType = nullptr;
	
	// Duplicate from base if available
	if (!BaseHeroTypePath.IsEmpty())
	{
		UFortHeroType* BaseHeroType = LoadObject<UFortHeroType>(nullptr, *BaseHeroTypePath);
		if (BaseHeroType)
		{
			HeroType = DuplicateObject<UFortHeroType>(BaseHeroType, HeroTypePackage, *HeroTypeName);
			if (HeroType)
			{
				HeroType->SetFlags(RF_Public | RF_Standalone);
			}
		}
	}
	
	if (!HeroType)
	{
		HeroType = NewObject<UFortHeroType>(HeroTypePackage, *HeroTypeName, RF_Public | RF_Standalone);
	}
	
	if (HeroType)
	{
		// Use reflection to set protected Specializations array
		UProperty* SpecializationsProperty = HeroType->GetClass()->FindPropertyByName(FName("Specializations"));
		if (SpecializationsProperty)
		{
			TArray<TSoftObjectPtr<UFortHeroSpecialization>>* SpecializationsPtr = SpecializationsProperty->ContainerPtrToValuePtr<TArray<TSoftObjectPtr<UFortHeroSpecialization>>>(HeroType);
			if (SpecializationsPtr)
			{
				SpecializationsPtr->Empty();
				SpecializationsPtr->Add(TSoftObjectPtr<UFortHeroSpecialization>(HeroSpecialization));
			}
		}
		
		// Set LargePreviewImage (IconL) on HeroType if provided
		if (!IconLPath.IsEmpty())
		{
			UTexture2D* IconL = LoadObject<UTexture2D>(nullptr, *IconLPath);
			if (IconL)
			{
				UProperty* LargePreviewImageProperty = HeroType->GetClass()->FindPropertyByName(FName("LargePreviewImage"));
				if (LargePreviewImageProperty)
				{
					TSoftObjectPtr<UTexture2D>* LargePreviewImagePtr = LargePreviewImageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UTexture2D>>(HeroType);
					if (LargePreviewImagePtr)
					{
						*LargePreviewImagePtr = TSoftObjectPtr<UTexture2D>(IconL);
					}
				}
			}
		}
		
		// Set SmallPreviewImage (Icon) on HeroType if provided
		if (!IconPath.IsEmpty())
		{
			UTexture2D* Icon = LoadObject<UTexture2D>(nullptr, *IconPath);
			if (Icon)
			{
				UProperty* SmallPreviewImageProperty = HeroType->GetClass()->FindPropertyByName(FName("SmallPreviewImage"));
				if (SmallPreviewImageProperty)
				{
					TSoftObjectPtr<UTexture2D>* SmallPreviewImagePtr = SmallPreviewImageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UTexture2D>>(HeroType);
					if (SmallPreviewImagePtr)
					{
						*SmallPreviewImagePtr = TSoftObjectPtr<UTexture2D>(Icon);
					}
				}
			}
		}
		
		// Set FrontendAnimMontageIdleOverride on HeroType if provided
		if (!FrontEndItemMontagePath.IsEmpty())
		{
			UAnimMontage* FrontendMontage = LoadObject<UAnimMontage>(nullptr, *FrontEndItemMontagePath);
			if (FrontendMontage)
			{
				UProperty* FrontendMontageProperty = HeroType->GetClass()->FindPropertyByName(FName("FrontendAnimMontageIdleOverride"));
				if (FrontendMontageProperty)
				{
					TSoftObjectPtr<UAnimMontage>* FrontendMontagePtr = FrontendMontageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UAnimMontage>>(HeroType);
					if (FrontendMontagePtr)
					{
						*FrontendMontagePtr = TSoftObjectPtr<UAnimMontage>(FrontendMontage);
					}
				}
			}
		}
		
		FAssetRegistryModule::AssetCreated(HeroType);
		HeroTypePackage->MarkPackageDirty();
		CreatedAssets.Add(HeroType);
	}
	
	// Create Athena Character Item Definition at /Game/Athena/Items/Cosmetics/Characters/Character_{ID}_A
	FString CharacterDefName = FString::Printf(TEXT("Character_%s_A"), *SkinCodeName);
	FString CharacterDefPackageName = CharacterDefPath / CharacterDefName;
	
	UPackage* CharacterDefPackage = CreatePackage(nullptr, *CharacterDefPackageName);
	UAthenaCharacterItemDefinition* CharacterDef = nullptr;
	
	// Duplicate from base if available
	if (!BaseCIDPath.IsEmpty())
	{
		UAthenaCharacterItemDefinition* BaseCID = LoadObject<UAthenaCharacterItemDefinition>(nullptr, *BaseCIDPath);
		if (BaseCID)
		{
			CharacterDef = DuplicateObject<UAthenaCharacterItemDefinition>(BaseCID, CharacterDefPackage, *CharacterDefName);
			if (CharacterDef)
			{
				CharacterDef->SetFlags(RF_Public | RF_Standalone);
			}
		}
	}
	
	if (!CharacterDef)
	{
		CharacterDef = NewObject<UAthenaCharacterItemDefinition>(CharacterDefPackage, *CharacterDefName, RF_Public | RF_Standalone);
	}
	
	if (CharacterDef)
	{
		CharacterDef->HeroDefinition = HeroType;
		
		// Set display name and description using reflection
		UProperty* DisplayNameProperty = CharacterDef->GetClass()->FindPropertyByName(FName("DisplayName"));
		if (DisplayNameProperty)
		{
			FText* DisplayNamePtr = DisplayNameProperty->ContainerPtrToValuePtr<FText>(CharacterDef);
			if (DisplayNamePtr)
			{
				*DisplayNamePtr = FText::FromString(DisplayName);
			}
		}
		
		UProperty* DescriptionProperty = CharacterDef->GetClass()->FindPropertyByName(FName("Description"));
		if (DescriptionProperty)
		{
			FText* DescriptionPtr = DescriptionProperty->ContainerPtrToValuePtr<FText>(CharacterDef);
			if (DescriptionPtr)
			{
				*DescriptionPtr = FText::FromString(Description);
			}
		}
		
		// Set icons if provided using reflection
		if (!IconLPath.IsEmpty())
		{
			UTexture2D* IconL = LoadObject<UTexture2D>(nullptr, *IconLPath);
			if (IconL)
			{
				UProperty* LargePreviewImageProperty = CharacterDef->GetClass()->FindPropertyByName(FName("LargePreviewImage"));
				if (LargePreviewImageProperty)
				{
					TSoftObjectPtr<UTexture2D>* LargePreviewImagePtr = LargePreviewImageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UTexture2D>>(CharacterDef);
					if (LargePreviewImagePtr)
					{
						*LargePreviewImagePtr = TSoftObjectPtr<UTexture2D>(IconL);
					}
				}
			}
		}
		if (!IconPath.IsEmpty())
		{
			UTexture2D* Icon = LoadObject<UTexture2D>(nullptr, *IconPath);
			if (Icon)
			{
				UProperty* SmallPreviewImageProperty = CharacterDef->GetClass()->FindPropertyByName(FName("SmallPreviewImage"));
				if (SmallPreviewImageProperty)
				{
					TSoftObjectPtr<UTexture2D>* SmallPreviewImagePtr = SmallPreviewImageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UTexture2D>>(CharacterDef);
					if (SmallPreviewImagePtr)
					{
						*SmallPreviewImagePtr = TSoftObjectPtr<UTexture2D>(Icon);
					}
				}
			}
		}
		
		// Set FrontEndItemMontage if provided
		if (!FrontEndItemMontagePath.IsEmpty())
		{
			UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, *FrontEndItemMontagePath);
			if (Montage)
			{
				UProperty* FrontEndAnimMontageProperty = CharacterDef->GetClass()->FindPropertyByName(FName("FrontEndAnimMontageIdleOverride"));
				if (FrontEndAnimMontageProperty)
				{
					TSoftObjectPtr<UAnimMontage>* FrontEndAnimMontagePtr = FrontEndAnimMontageProperty->ContainerPtrToValuePtr<TSoftObjectPtr<UAnimMontage>>(CharacterDef);
					if (FrontEndAnimMontagePtr)
					{
						*FrontEndAnimMontagePtr = TSoftObjectPtr<UAnimMontage>(Montage);
					}
				}
			}
		}
		
		FAssetRegistryModule::AssetCreated(CharacterDef);
		CharacterDefPackage->MarkPackageDirty();
		CreatedAssets.Add(CharacterDef);
	}
	
	// Save all packages
	TArray<UPackage*> PackagesToSave;
	for (UObject* Asset : CreatedAssets)
	{
		PackagesToSave.AddUnique(Asset->GetOutermost());
	}
	
	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, false, false);
	
	// Sync content browser to the main character asset
	if (CharacterDef)
	{
		FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
		TArray<UObject*> SyncAssets;
		SyncAssets.Add(CharacterDef);
		ContentBrowserModule.Get().SyncBrowserToAssets(SyncAssets);
	}
	
	FMessageDialog::Open(EAppMsgType::Ok, 
		FText::Format(LOCTEXT("CharacterCreated", "Character data assets created successfully!\n\nCreated {0} assets at:\n{1}"), 
			FText::AsNumber(CreatedAssets.Num()), 
			FText::FromString(SurgePath)));
}

#undef LOCTEXT_NAMESPACE
